#ifndef KWP_TIMER_H
#define KWP_TIMER_H

/* ================================================ INCLUDES =============================================== */
#include "statusRetCodes.h"
#include "timing_if.h"

/* ================================================= MACROS ================================================ */
/* ======================================= TYPEDEFS, ENUMS, STRUCTS ======================================== */
typedef struct
{
    volatile uint32_t  timeout_start_ms;     /* Timestamp when timeout started */
    volatile uint32_t  timeout_duration_ms;  /* Timeout duration for wrap-around safe comparison */
    timing_callback_t  timeout_callback;
    void              *timeout_user_data;
    volatile bool      timeout_active;
    volatile bool      timeout_expired;

    uint32_t timerClk;
    uint32_t rstTimer;
    uint32_t timer;
    uint32_t timerPrescaler;
    uint32_t event;
    uint32_t flag;

#ifdef LIBOBD2_SPT_KEEP_ALIVE_SERVICE
    /* Keep-alive periodic timer (start_periodic). Its ISR (tim3_isr) runs the library's callback directly,
     * at the lowest priority: no OS needed. One periodic timer serves one context. */
    uint32_t periodicTimerClk;     /* RCC_TIM3 */
    uint32_t periodicTimer;        /* TIM3 */
    uint8_t  periodicIrq;          /* NVIC_TIM3_IRQ */
    uint32_t periodicPrescaler;    /* timer clock down to 10 kHz (e.g. 170 MHz -> 16999) */

    timing_callback_t periodicCallback;
    void *periodicUserData;
#endif /* LIBOBD2_SPT_KEEP_ALIVE_SERVICE */
}timerCtx_t;
/* ============================================ INLINE FUNCTIONS =========================================== */
/* ======================================= EXTERN GLOBAL VARIABLES ========================================= */
/* =============================================== MODULE API ============================================== */
obd_tmr_status_t TMR_Init(void *pHandle);
uint32_t TMR_GetTimeMs(void *pHandle);
void TMR_DelayMs(void *pHandle, uint32_t delay_ms);
obd_tmr_status_t TMR_StartTimeout(void *pHandle, uint32_t timeout_ms, timing_callback_t callback, void *pUserData);
obd_tmr_status_t TMR_StopTimeout(void *pHandle);
bool TMR_IsTimeoutExpired(void *pHandle);
#ifdef LIBOBD2_SPT_KEEP_ALIVE_SERVICE
obd_tmr_status_t TMR_StartPeriodic(void *pHandle, uint32_t period_ms, timing_callback_t callback, void *pUserData);
obd_tmr_status_t TMR_StopPeriodic(void *pHandle);
#endif /* LIBOBD2_SPT_KEEP_ALIVE_SERVICE */

/* Debug helpers – freeze/resume the logical clock at GDB breakpoints */
void KWP_TMR_Pause(void);
void KWP_TMR_Resume(void);

#endif /* KWP_TIMER_H */
