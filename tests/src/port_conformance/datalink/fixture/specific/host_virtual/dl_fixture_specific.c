/* ================================================ INCLUDES =============================================== */
#include "dl_fixture.h"
#include "unity.h"
#include <string.h>

/* ================================================= MACROS ================================================ */
#define TIME_STEP      10u        /* virtual ms consumed by every UART poll */
#define ECU_BYTE_GAP   5u         /* ECU inter-byte time (P1), below the poll step */
#define HDR_LEN        3u
#define TARGET_ADDR    0x33u      /* 5-baud wake-up address */
#define BITBANG_TIME   (10u * 200u) /* 10 bits at 5 baud */

/* Time the tester needs to send a request of 'dataLen' bytes: P3 idle, then P4 after each byte */
#define REQ_DURATION(dataLen) (P3_TIME_MIN + (HDR_LEN + (dataLen) + 1u) * P4_TIME_MIN)

/* ============================================ LOCAL VARIABLES ============================================ */
static const header_t headerEcu    = { .fmt = 0x48u, .trgAddr = 0x6Bu, .srcAddr = 0x12u };
static const header_t headerTester = { .fmt = 0x68u, .trgAddr = 0x6Au, .srcAddr = 0xF1u };

/* ======================================= LOCAL FUNCTION DECLARATIONS ===================================== */
extern uint8_t ISO9141_ComputeChecksum(const header_t *header, const obd_data_t *data, size_t dataLen);

static obd_tmr_status_t keepTimer(void *pHandle);
static bool keepLine(void *handle);
static void lineWriteAt(uint32_t time, uint8_t byte);

/* timer/transport inits that keep both: DL_Connect would otherwise zero timeStep and drop the queued ECU bytes */
static obd_timing_ops_t tmrOps =
{
    .timer_init         = keepTimer,
    .delay_ms           = TMR_DelayMs,
    .get_time_ms        = TMR_GetTimeMs,
    .is_timeout_expired = TMR_IsTimeoutExpired,
    .start_timeout      = TMR_StartTimeout,
    .stop_timeout       = TMR_StopTimeout,
};

static obd_uart_ops_t uartOps =
{
    .init        = keepLine,
    .send_byte   = UART_WriteByte,
    .recv_byte   = UART_RecvByte,
    .send_pulse  = UART_SendPulse,
    .switch_mode = UART_SwitchMode,
    .flush_rx    = UART_FlushRx,
};

/* ============================================ GLOBAL VARIABLES =========================================== */
/* ======================================== LOCAL FUNCTION DEFINITIONS ===================================== */
static obd_tmr_status_t keepTimer(void *pHandle)
{
    (void)pHandle;
    return OBD_TMR_OK;
}

static bool keepLine(void *handle)
{
    (void)handle;
    return true;
}

/* Puts one ECU byte on the line at virtual time 'time' without moving the clock */
static void lineWriteAt(uint32_t time, uint8_t byte)
{
    const uint32_t now = dlFx.line.timer.timeNow;

    dlFx.line.timer.timeNow = time;
    UART_WriteByte(&dlFx.line.uart, byte);
    dlFx.line.timer.timeNow = now;
}

/* ================================================ MODULE API ============================================= */
void DLFX_SetUpLinePlatformSpecific(void)
{
    /* clock at 0, empty line */
    dlFx.line.timer = (virtTmrCtx_t){ .timeStep = TIME_STEP };
    dlFx.line.uart  = (virtUartLinkCtx_t){ .tmrHandle = &dlFx.line.timer };
    TEST_ASSERT_TRUE(UART_Init(&dlFx.line.uart));

    dlFx.uartIf = (obd_uart_if_t){ .pUartOps = &uartOps, .pUartHandle = &dlFx.line.uart };
    dlFx.tmrIf  = (obd_tmr_if_t){ .pTimingOps = &tmrOps, .pTimingHandle = &dlFx.line.timer };
}

void DLFX_ConnectPlatformSpecific(void)
{
    /* no ECU to run DL_Connect against: the connection is made up */
    dlFx.proto = (iso9141_ctx_t){ .header = headerTester, .protocol = ISO9141, .kb1 = 0x08u, .kb2 = 0x08u };
    dlFx.link  = (dataLink_if_t)
    {
        .pDlHandle        = &dlFx.proto,
        .pUart            = &dlFx.uartIf,
        .pTmr             = &dlFx.tmrIf,
        .connect          = ISO9141_Connect,
        .send_request     = ISO9141_SendRequest,
        .recv_response    = ISO9141_RecvResponse,
    };
}

void DLFX_PreConnectSetUpPlatformSpecific(void)
{
    uint32_t time = ISO9141_W5_TIME_MIN + BITBANG_TIME + ISO9141_W1_TIME_MIN;

    /* the tester starts at t=0: W5, the address at 5 baud, then the ECU answers W1..W4 apart */
    lineWriteAt(time, 0x55u);
    time += ISO9141_W2_TIME_MIN;
    lineWriteAt(time, 0x08u);
    time += ISO9141_W3_TIME_MIN;
    lineWriteAt(time, 0x08u);
    time += 3u * ISO9141_W4_TIME_MIN; /* tester waits W4, sends ~KB2, then the ECU waits W4 */
    lineWriteAt(time, (uint8_t)(~TARGET_ADDR));
}

void DLFX_PreRequestSetUpPlatformSpecific(const obd_data_t *request, size_t dataLen)
{
    const obd_data_t answer = { .sid = 0x41u, .param = { 0x00u, 0xBEu, 0x1Fu, 0xA8u, 0x13u } };
    const size_t answerLen = 6u;
    const uint32_t firstByte = dlFx.line.timer.timeNow + REQ_DURATION((uint32_t)dataLen) + P2_TIME_MIN;
    uint8_t frame[HDR_LEN + sizeof(obd_data_t) + 1u] = {0};
    size_t frameLen = 0u;

    TEST_ASSERT_TRUE_MESSAGE((0x01u == request->sid) && (0x00u == request->param[0]),
                             "virtual ECU: only 01 00 is answered");

    /* the ECU answers P2 min after the request, its bytes ECU_BYTE_GAP apart */
    frame[frameLen++] = headerEcu.fmt;
    frame[frameLen++] = headerEcu.trgAddr;
    frame[frameLen++] = headerEcu.srcAddr;
    memcpy(&frame[frameLen], &answer, answerLen);
    frameLen += answerLen;
    frame[frameLen++] = ISO9141_ComputeChecksum(&headerEcu, &answer, answerLen);

    for (size_t idx = 0u; idx < frameLen; idx++)
    {
        lineWriteAt(firstByte + (uint32_t)idx * ECU_BYTE_GAP, frame[idx]);
    }
}
