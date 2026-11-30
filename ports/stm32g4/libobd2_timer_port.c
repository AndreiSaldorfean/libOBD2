/* ================================================ INCLUDES =============================================== */
#include "libobd2.h"
#include "libobd2_timer_port.h"
#include <stddef.h>
#include "libopencm3/cm3/cortex.h"
#include "libopencm3/cm3/nvic.h"
#include "libopencm3/stm32/g4/nvic.h"
#include "libopencm3/stm32/g4/rcc.h"
#include "libopencm3/stm32/g4/timer.h"
#include "statusRetCodes.h"
#include "utils.h"

/* ================================================= MACROS ================================================ */
/*
 * The timer runs as a free-running 32-bit microsecond counter: ctx->timerPrescaler
 * divides the timer clock down to 1 MHz (e.g. 170 MHz -> 169). A 32-bit counter
 * wraps after ~71 minutes.
 */
#define TMR_US_PER_MS     (1000U)
#define TMR_COUNTER_MAX   (0xFFFFFFFFU)

/* ============================================ LOCAL VARIABLES ============================================ */
bool isTimerStopped = 0;

/* ============================================ GLOBAL VARIABLES =========================================== */
/* ======================================= LOCAL FUNCTION DECLARATIONS ===================================== */
static inline uint32_t TMR_GetTimeUs(const timerCtx_t *ctx);

static bool TMR_Init_Validate(const timerCtx_t *ctx);
static void TMR_Init_Execute(timerCtx_t *ctx);

/* ======================================== LOCAL FUNCTION DEFINITIONS ===================================== */
/******************************************
* title: TMR_GetTimeUs
* brief: Current time in microseconds, read straight from the counter
*        (wraps after ~71 minutes).
******************************************/
static inline uint32_t TMR_GetTimeUs(const timerCtx_t *ctx)
{
    return timer_get_counter(ctx->timer);
}

/******************************************
* title: TMR_Init_Validate
* brief: Checks the arguments of TMR_Init.
******************************************/
static bool TMR_Init_Validate(const timerCtx_t *ctx)
{
    return (NULL != ctx);
}

/******************************************
* title: TMR_Init_Execute
* brief: Clears the timeout state and, unless another context already started
*        it, configures and starts the free-running microsecond counter.
******************************************/
static void TMR_Init_Execute(timerCtx_t *ctx)
{
    ctx->timeout_active  = false;
    ctx->timeout_expired = false;

    /* If the counter is already running (e.g. a second context sharing the
     * same TIM2 32-bit clock), stop here – do NOT touch the hardware or the
     * free-running counter will be lost. */
    OBD2_IF_COND_GOTO_EXIT(0U != (TIM_CR1(ctx->timer) & TIM_CR1_CEN));

    /* Enable TIM2 clock */
    rcc_periph_clock_enable(ctx->timerClk);

    /* Reset TIM2 peripheral to defaults */
    rcc_periph_reset_pulse(ctx->rstTimer);

    /* Disable counter during configuration */
    timer_disable_counter(ctx->timer);

    /*
     * Configure TIM2 as free-running 32-bit microsecond counter.
     * No interrupts needed - just read the counter directly.
     */
    timer_set_prescaler(ctx->timer, ctx->timerPrescaler);

    /* Disable preload for immediate prescaler update */
    timer_disable_preload(ctx->timer);
    timer_continuous_mode(ctx->timer);

    /* Set period to max (32-bit) - free-running counter */
    timer_set_period(ctx->timer, TMR_COUNTER_MAX);

    /* Generate update event to load prescaler immediately */
    timer_generate_event(ctx->timer, ctx->event);

    /* Clear the update flag that was set by the UG event */
    timer_clear_flag(ctx->timer, ctx->flag);

    /* Reset counter to 0 */
    timer_set_counter(ctx->timer, 0);

    /* Start the counter */
    timer_enable_counter(ctx->timer);

exit:
    return;
}

/* ================================================ MODULE API ============================================= */
/******************************************
* title: KWP_TMR_Pause
* brief: Freezes the TIM2 counter (GDB hook-stop), so no time passes while
*        the target is halted.
******************************************/
void KWP_TMR_Pause(void)
{
    timer_disable_counter(TIM2);
    isTimerStopped = 1;
}

/******************************************
* title: KWP_TMR_Resume
* brief: Restarts the TIM2 counter (GDB hook-run) from where it stopped.
******************************************/
void KWP_TMR_Resume(void)
{
    timer_enable_counter(TIM2);
    isTimerStopped = 0;
}

/******************************************
* title: TMR_Init
* brief: Starts the microsecond counter (once) and clears the timeout.
******************************************/
obd_tmr_status_t TMR_Init(void *pHandle)
{
    timerCtx_t *ctx = (timerCtx_t *)pHandle;
    obd_tmr_status_t tmrStatus = OBD_TMR_ERR_INVALID_ARG;

    OBD2_IF_COND_GOTO_EXIT(!TMR_Init_Validate(ctx));
    TMR_Init_Execute(ctx);
    tmrStatus = OBD_TMR_OK;

exit:
    return tmrStatus;
}

/******************************************
* title: TMR_GetTimeMs
* brief: Current time in milliseconds.
******************************************/
uint32_t TMR_GetTimeMs(void *pHandle)
{
    timerCtx_t *ctx = (timerCtx_t *)pHandle;

    OBD2_DEBUG_ASSERT(NULL != ctx);

    return TMR_GetTimeUs(ctx) / TMR_US_PER_MS;
}

/******************************************
* title: TMR_DelayMs
* brief: Waits delay_ms, busy-polling the hardware counter for exact ms
*        timing.
******************************************/
void TMR_DelayMs(void *pHandle, uint32_t delay_ms)
{
    timerCtx_t *ctx = (timerCtx_t *)pHandle;
    uint32_t start_us = 0;
    uint32_t delay_us = delay_ms * TMR_US_PER_MS;

    OBD2_DEBUG_ASSERT(NULL != ctx);

    start_us = TMR_GetTimeUs(ctx);

    /* Busy-waits on the hardware counter: exact ms timing, no OS needed, and safe in the keep-alive ISR.
     * An RTOS application that wants to yield instead wraps delay_ms in its own port. */
    while ((TMR_GetTimeUs(ctx) - start_us) < delay_us);
}

/******************************************
* title: TMR_StartTimeout
* brief: Arms the timeout timeout_ms from now; callback runs when
*        TMR_IsTimeoutExpired sees it expire.
******************************************/
obd_tmr_status_t TMR_StartTimeout(void *pHandle, uint32_t timeout_ms, timing_callback_t callback, void *pUserData)
{
    timerCtx_t *ctx = (timerCtx_t *)pHandle;

    OBD2_DEBUG_ASSERT(NULL != ctx);

    cm_disable_interrupts();

    ctx->timeout_callback    = callback;
    ctx->timeout_user_data   = pUserData;
    ctx->timeout_start_ms    = TMR_GetTimeUs(ctx) / TMR_US_PER_MS;
    ctx->timeout_duration_ms = timeout_ms;
    ctx->timeout_expired     = false;
    ctx->timeout_active      = true;

    cm_enable_interrupts();

    return OBD_TMR_OK;
}

/******************************************
* title: TMR_StopTimeout
* brief: Disarms the timeout; a stopped timeout never reports expired.
******************************************/
obd_tmr_status_t TMR_StopTimeout(void *pHandle)
{
    timerCtx_t *ctx = (timerCtx_t *)pHandle;

    OBD2_DEBUG_ASSERT(NULL != ctx);

    ctx->timeout_active  = false;
    ctx->timeout_expired = false;

    return OBD_TMR_OK;
}

/******************************************
* title: TMR_IsTimeoutExpired
* brief: True once the armed timeout has run out (wrap-around safe); runs the
*        callback the first time it sees it expire.
******************************************/
bool TMR_IsTimeoutExpired(void *pHandle)
{
    timerCtx_t *ctx = (timerCtx_t *)pHandle;
    uint32_t elapsed = 0;

    OBD2_DEBUG_ASSERT(NULL != ctx);

    if (ctx->timeout_active)
    {
        elapsed = (TMR_GetTimeUs(ctx) / TMR_US_PER_MS) - ctx->timeout_start_ms;

        if (elapsed >= ctx->timeout_duration_ms)
        {
            ctx->timeout_active  = false;
            ctx->timeout_expired = true;

            if (NULL != ctx->timeout_callback)
            {
                ctx->timeout_callback(ctx->timeout_user_data);
            }
        }
    }

    return ctx->timeout_expired;
}

#ifdef LIBOBD2_SPT_KEEP_ALIVE_SERVICE
/* =============================================== KEEP-ALIVE ============================================== */
#define TMR_PERIODIC_TICKS_PER_MS (10U)    /* the periodic timer counts at 10 kHz: 16-bit ARR covers up to 6.5 s */
#define TMR_PERIODIC_IRQ_PRIO     (0xF0U)  /* lowest priority (4 priority bits): only thread mode waits for it */

/* The vector table calls tim3_isr() without arguments, so the port remembers the one context it serves:
 * one periodic timer serves one context (TMR_StartPeriodic refuses a second one). */
static timerCtx_t *volatile pPeriodicCtx = NULL;

/******************************************
* title: tim3_isr
* brief: The port's periodic ISR. Runs the library's callback (one K-line
*        exchange, up to ~150 ms) directly. The UART is polled and the time
*        base is a free-running counter, so the exchange needs no other
*        interrupt. The timer is stopped while the callback runs, so the ISR
*        cannot queue up behind itself; the next tick comes one full period
*        after the exchange ended.
*        Its name is fixed by the vector table, so the periodic timer is
*        TIM3 (periodicTimer / periodicIrq must name it).
******************************************/
void tim3_isr(void)
{
    timerCtx_t *ctx = pPeriodicCtx;

    timer_disable_counter(TIM3);
    timer_clear_flag(TIM3, TIM_SR_UIF);

    if ((NULL != ctx) && (NULL != ctx->periodicCallback))
    {
        ctx->periodicCallback(ctx->periodicUserData);

        timer_set_counter(ctx->periodicTimer, 0U);
        timer_enable_counter(ctx->periodicTimer);
    }
}

/******************************************
* title: TMR_StartPeriodic
* brief: (Re)starts the periodic timer with an update interrupt every
*        period_ms, at the lowest interrupt priority.
******************************************/
obd_tmr_status_t TMR_StartPeriodic(void *pHandle, uint32_t period_ms, timing_callback_t callback, void *pUserData)
{
    timerCtx_t *ctx = (timerCtx_t *)pHandle;
    obd_tmr_status_t tmrStatus = OBD_TMR_ERR_INVALID_ARG;

    OBD2_IF_COND_GOTO_EXIT((NULL == ctx) || (NULL == callback) || (0U == period_ms));
    OBD2_IF_COND_GOTO_EXIT((period_ms * TMR_PERIODIC_TICKS_PER_MS) > 0x10000U);
    OBD2_IF_COND_GOTO_EXIT((TIM3 != ctx->periodicTimer) || (NVIC_TIM3_IRQ != ctx->periodicIrq));
    /* TIM3 already serves another context */
    OBD2_IF_COND_GOTO_EXIT((NULL != pPeriodicCtx) && (ctx != pPeriodicCtx));

    (void)TMR_StopPeriodic(ctx);

    ctx->periodicCallback = callback;
    ctx->periodicUserData = pUserData;
    pPeriodicCtx          = ctx;

    rcc_periph_clock_enable(ctx->periodicTimerClk);
    timer_set_prescaler(ctx->periodicTimer, ctx->periodicPrescaler);
    timer_continuous_mode(ctx->periodicTimer);
    timer_set_period(ctx->periodicTimer, (period_ms * TMR_PERIODIC_TICKS_PER_MS) - 1U);
    timer_generate_event(ctx->periodicTimer, TIM_EGR_UG);
    timer_clear_flag(ctx->periodicTimer, TIM_SR_UIF);
    timer_set_counter(ctx->periodicTimer, 0U);
    timer_enable_irq(ctx->periodicTimer, TIM_DIER_UIE);
    nvic_set_priority(ctx->periodicIrq, TMR_PERIODIC_IRQ_PRIO);
    nvic_enable_irq(ctx->periodicIrq);
    timer_enable_counter(ctx->periodicTimer);
    tmrStatus = OBD_TMR_OK;

exit:
    return tmrStatus;
}

/******************************************
* title: TMR_StopPeriodic
* brief: Stops the periodic timer. Called from thread mode, it can never
*        overlap the ISR (the ISR runs to the end before thread mode resumes).
******************************************/
obd_tmr_status_t TMR_StopPeriodic(void *pHandle)
{
    timerCtx_t *ctx = (timerCtx_t *)pHandle;

    OBD2_DEBUG_ASSERT(NULL != ctx);

    /* A context without a periodic timer has nothing to stop */
    if (0U == ctx->periodicTimer)
    {
        return OBD_TMR_OK;
    }

    nvic_disable_irq(ctx->periodicIrq);
    timer_disable_irq(ctx->periodicTimer, TIM_DIER_UIE);
    timer_disable_counter(ctx->periodicTimer);
    ctx->periodicCallback = NULL;
    if (ctx == pPeriodicCtx)
    {
        pPeriodicCtx = NULL;
    }

    return OBD_TMR_OK;
}
#endif /* LIBOBD2_SPT_KEEP_ALIVE_SERVICE */
