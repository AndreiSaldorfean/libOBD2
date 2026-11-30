/* ================================================ INCLUDES =============================================== */
#include "app_fixture.h"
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
void APPFX_SetUpLinePlatformSpecific(void)
{
    appFx.line.timer = (serialTmrCtx_t){0};
    appFx.line.pUart = SERIAL_LINE_Uart();
    TEST_ASSERT_EQUAL(OBD_TMR_OK, TMR_Init(&appFx.line.timer));

    appFx.uartIf = (obd_uart_if_t){ .pUartOps = &uartOps, .pUartHandle = appFx.line.pUart };
    appFx.tmrIf  = (obd_tmr_if_t){ .pTimingOps = &tmrOps, .pTimingHandle = &appFx.line.timer };
}

void APPFX_ConnectPlatformSpecific(void)
{
    obd_status_t status = {0};

    /* What the car supports is only known from LibOBD2_Init: keep the session it opened and open a new
     * one when there is none.
     * TODO: the car drops the session after P3 max without a request; until the session is kept alive
     * (#96) a test that runs after a long pause fails on its first request. */
    if (!appFx.ctx.connectionStatus)
    {
        APPFX_SetUpConnection(ISO9141);
        APPFX_PreInitSetUpPlatformSpecific();
        status = LibOBD2_Init(&appFx.ctx);
        TEST_ASSERT_EQUAL_HEX16_MESSAGE(OBD_STATUS_OK, status.response, "LibOBD2_Init against the ECU");
        TEST_ASSERT_EQUAL_HEX16_MESSAGE(OBD_STATUS_OK, status.timeout, "LibOBD2_Init against the ECU");
    }
}

void APPFX_PreInitSetUpPlatformSpecific(void)
{
    /* a 5-baud init is only answered once the car has dropped the last session */
    TMR_DelayMs(&appFx.line.timer, P3_TIME_MAX);
}

void APPFX_PreRequestSetUpPlatformSpecific(libobd2_sid_t obdSid)
{
    /* the car answers */
    (void)obdSid;
}
