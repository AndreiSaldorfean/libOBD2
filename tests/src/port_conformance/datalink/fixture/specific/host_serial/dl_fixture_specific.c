/* ================================================ INCLUDES =============================================== */
#include "dl_fixture.h"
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

/* The ISO9141 session DLFX_ConnectPlatformSpecific opened with the car: tests may clear dlFx.proto and
 * dlFx.link, so what the session needs is kept here */
static bool          isSessionOpen = false;
static iso9141_ctx_t sessionProto;
static dataLink_if_t sessionLink;

/* ============================================ GLOBAL VARIABLES =========================================== */
/* ======================================= LOCAL FUNCTION DECLARATIONS ===================================== */
/* ======================================== LOCAL FUNCTION DEFINITIONS ===================================== */
/* ================================================ MODULE API ============================================= */
void DLFX_SetUpLinePlatformSpecific(void)
{
    dlFx.line.timer = (serialTmrCtx_t){0};
    dlFx.line.pUart = SERIAL_LINE_Uart();
    TEST_ASSERT_EQUAL(OBD_TMR_OK, TMR_Init(&dlFx.line.timer));

    dlFx.uartIf = (obd_uart_if_t){ .pUartOps = &uartOps, .pUartHandle = dlFx.line.pUart };
    dlFx.tmrIf  = (obd_tmr_if_t){ .pTimingOps = &tmrOps, .pTimingHandle = &dlFx.line.timer };
}

void DLFX_ConnectPlatformSpecific(void)
{
    obd_status_t status = {0};

    /* TODO: the car drops the session after P3 max without a request; until the session is kept alive
     * (#96) a test that runs after a long pause fails on its first request. */
    if (!isSessionOpen)
    {
        DLFX_SetUpLine();
        DLFX_PreConnectSetUpPlatformSpecific();
        status = DL_Connect(&dlFx.link);
        TEST_ASSERT_EQUAL_HEX16_MESSAGE(OBD_STATUS_OK, status.response, "DL_Connect against the ECU");
        TEST_ASSERT_EQUAL_HEX16_MESSAGE(OBD_STATUS_OK, status.timeout, "DL_Connect against the ECU");

        sessionProto  = dlFx.proto;
        sessionLink   = dlFx.link;
        isSessionOpen = true;
    }

    dlFx.proto = sessionProto;
    dlFx.link  = (dataLink_if_t)
    {
        .pDlHandle        = &dlFx.proto,
        .pUart            = &dlFx.uartIf,
        .pTmr             = &dlFx.tmrIf,
        .connect          = sessionLink.connect,
        .send_request     = sessionLink.send_request,
        .recv_response    = sessionLink.recv_response,
    };
}

void DLFX_PreConnectSetUpPlatformSpecific(void)
{
    /* a 5-baud init is only answered once the car has dropped the last session */
    TMR_DelayMs(&dlFx.line.timer, P3_TIME_MAX);
    isSessionOpen = false;
}

void DLFX_PreRequestSetUpPlatformSpecific(const obd_data_t *request, size_t dataLen)
{
    /* the car answers */
    (void)request;
    (void)dataLen;
}
