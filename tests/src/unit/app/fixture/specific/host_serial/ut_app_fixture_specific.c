/* ================================================ INCLUDES =============================================== */
#include "ut_app_fixture.h"
#include "serial_line.h"
#include "unity.h"

/* ================================================= MACROS ================================================ */
/* ============================================ LOCAL VARIABLES ============================================ */
static obd_timing_ops_t tmrOps =
{
    .timer_init         = TMR_Init,
    .delay_ms           = TMR_DelayMs,
    .get_time_ms        = TMR_GetTimeMs,
    .is_timeout_expired = TMR_IsTimeoutExpired,
    .start_timeout      = TMR_StartTimeout,
    .stop_timeout       = TMR_StopTimeout,
};

static obd_uart_ops_t uartOps =
{
    .init        = UART_Init,
    .send_byte   = UART_WriteByte,
    .recv_byte   = UART_RecvByte,
    .send_pulse  = UART_SendPulse,
    .switch_mode = UART_SwitchMode,
    .flush_rx    = UART_FlushRx,
};

/* ============================================ GLOBAL VARIABLES =========================================== */
/* ======================================= LOCAL FUNCTION DECLARATIONS ===================================== */
/* ======================================== LOCAL FUNCTION DEFINITIONS ===================================== */
/* ================================================ MODULE API ============================================= */
void UTAPPFX_SetUpLinePlatformSpecific(void)
{
    utAppFx.line.timer = (serialTmrCtx_t){0};
    utAppFx.line.pUart = SERIAL_LINE_Uart();
    TEST_ASSERT_EQUAL(OBD_TMR_OK, TMR_Init(&utAppFx.line.timer));

    utAppFx.uartIf = (obd_uart_if_t){ .pUartOps = &uartOps, .pUartHandle = utAppFx.line.pUart };
    utAppFx.tmrIf  = (obd_tmr_if_t){ .pTimingOps = &tmrOps, .pTimingHandle = &utAppFx.line.timer };
}

void UTAPPFX_EcuAnswers(size_t requestLen, const obd_data_t *answer, size_t answerLen)
{
    (void)requestLen;
    (void)answer;
    (void)answerLen;
    TEST_IGNORE_MESSAGE("host_serial: no session for the car to answer in; port conformance runs the keep-alive against the car");
}

void UTAPPFX_EcuIsSilent(void)
{
    TEST_IGNORE_MESSAGE("host_serial: a car cannot be made silent on demand");
}

void UTAPPFX_EcuAnswersInit(void)
{
    TEST_IGNORE_MESSAGE("host_serial: the car's session belongs to the port conformance suite");
}
