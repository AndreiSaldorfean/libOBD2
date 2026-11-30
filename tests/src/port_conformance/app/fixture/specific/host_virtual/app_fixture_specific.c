/* ================================================ INCLUDES =============================================== */
#include "app_fixture.h"
#include "ecu_libobd2.h"
#include "iso15031_5.h"
#include "unity.h"
#include <string.h>

/* ================================================= MACROS ================================================ */
#define TIME_STEP    10u /* virtual ms consumed by every UART poll of the tester */
#define ECU_BYTE_GAP 5u  /* ECU inter-byte time (P1), <= the poll step so every byte is ready when polled */
#define HDR_LEN      3u
#define TARGET_ADDR  0x33u

/* Virtual time at which the tester is connected after the 5-baud init of APPFX_PreInitSetUpPlatformSpecific:
 * the ECU sends ~address (its last byte) here and the tester reads it one poll later */
#define INIT_CONNECT_END (ISO9141_W5_TIME_MIN + 2000u + ISO9141_W1_TIME_MIN + ISO9141_W2_TIME_MIN + \
                          ISO9141_W3_TIME_MIN + 3u * ISO9141_W4_TIME_MIN + TIME_STEP)

/* Time the tester needs to send a request of 'dataLen' bytes (sid + params): P3 idle, then P4 after each byte */
#define REQ_DURATION(dataLen) (P3_TIME_MIN + (HDR_LEN + (dataLen) + 1u) * P4_TIME_MIN)

/* ============================================ LOCAL VARIABLES ============================================ */
static const header_t headerEcu    = { .fmt = 0x48u, .trgAddr = 0x6Bu, .srcAddr = 0x12u };
static const header_t headerTester = { .fmt = 0x68u, .trgAddr = 0x6Au, .srcAddr = 0xF1u };

/* ======================================= LOCAL FUNCTION DECLARATIONS ===================================== */
extern uint8_t ISO9141_ComputeChecksum(const header_t *header, const obd_data_t *data, size_t dataLen);
extern const libobd2_service_t libobd2Services[OBD2_MAX_NUM_SERVICES];

static obd_tmr_status_t keepTimer(void *pHandle);
static bool keepLine(void *handle);
static uint32_t queueEcuFrame(uint32_t reqEnd, const uint8_t *data, size_t dataLen);
static void setEcuSupportsAll(obd_ctx_t *ctx);

/* timer/transport inits that keep both: DL_Connect would otherwise zero timeStep and drop the queued ECU bytes */
static obd_timing_ops_t tmrOps =
{
    .timer_init         = keepTimer,
    .delay_ms           = TMR_DelayMs,
    .get_time_ms        = TMR_GetTimeMs,
    .is_timeout_expired = TMR_IsTimeoutExpired,
    .start_timeout      = TMR_StartTimeout,
    .stop_timeout       = TMR_StopTimeout,
#ifdef LIBOBD2_SPT_KEEP_ALIVE_SERVICE
    .start_periodic     = TMR_StartPeriodic,
    .stop_periodic      = TMR_StopPeriodic,
#endif /* LIBOBD2_SPT_KEEP_ALIVE_SERVICE */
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

/* Queues one ECU frame 48 6B 12 <data> <cs>: the format byte P2 min after 'reqEnd' (the virtual time at
 * which the tester stopped talking), the rest ECU_BYTE_GAP apart; the clock is left where it was. Returns the
 * virtual time at which the tester has read the whole frame. */
static uint32_t queueEcuFrame(uint32_t reqEnd, const uint8_t *data, size_t dataLen)
{
    uint8_t frame[HDR_LEN + sizeof(obd_data_t) + 1u] = {0};
    obd_data_t obdData = {0};
    size_t frameLen = 0;
    const uint32_t firstByteTime = reqEnd + P2_TIME_MIN;
    const uint32_t now = appFx.line.timer.timeNow;
    uint32_t firstPoll = 0u;

    memcpy(&obdData, data, dataLen);
    frame[frameLen++] = headerEcu.fmt;
    frame[frameLen++] = headerEcu.trgAddr;
    frame[frameLen++] = headerEcu.srcAddr;
    memcpy(&frame[frameLen], data, dataLen);
    frameLen += dataLen;
    frame[frameLen++] = ISO9141_ComputeChecksum(&headerEcu, &obdData, dataLen);

    for (size_t idx = 0; idx < frameLen; idx++)
    {
        appFx.line.timer.timeNow = firstByteTime + (uint32_t)idx * ECU_BYTE_GAP;
        UART_WriteByte(&appFx.line.uart, frame[idx]);
    }
    appFx.line.timer.timeNow = now;

    /* first poll that sees the format byte, then one poll per byte */
    firstPoll = reqEnd + ((P2_TIME_MIN / TIME_STEP) + 1u) * TIME_STEP;
    return firstPoll + (uint32_t)frameLen * TIME_STEP;
}

/* What LibOBD2_Init would have learnt from an ECU supporting every sid and PID */
static void setEcuSupportsAll(obd_ctx_t *ctx)
{
    for (size_t slot = 0u; slot < MAX_NUM_OF_SIDS_WITH_PIDS; slot++)
    {
        ctx->supportedSids[0][slot] = true;
        for (size_t range = 0u; range < LIBOBD2_PID_RANGES; range++)
        {
            ctx->supportedPids[0][slot][range] = 0xFFFFFFFFu;
        }
    }
}

/* ================================================ MODULE API ============================================= */
void APPFX_SetUpLinePlatformSpecific(void)
{
    /* clock at 0, empty line */
    appFx.line.timer = (virtTmrCtx_t){ .timeStep = TIME_STEP };
    appFx.line.uart  = (virtUartLinkCtx_t){ .tmrHandle = &appFx.line.timer };
    TEST_ASSERT_TRUE(UART_Init(&appFx.line.uart));

    appFx.uartIf = (obd_uart_if_t){ .pUartOps = &uartOps, .pUartHandle = &appFx.line.uart };
    appFx.tmrIf  = (obd_tmr_if_t){ .pTimingOps = &tmrOps, .pTimingHandle = &appFx.line.timer };
}

void APPFX_ConnectPlatformSpecific(void)
{
    /* no ECU to run LibOBD2_Init against: the connection and what the ECU supports are made up */
    appFx.proto = (iso9141_ctx_t){ .header = headerTester, .protocol = ISO9141, .kb1 = 0x08u, .kb2 = 0x08u };
    appFx.link  = (dataLink_if_t)
    {
        .pDlHandle        = &appFx.proto,
        .pUart            = &appFx.uartIf,
        .pTmr             = &appFx.tmrIf,
        .connect          = ISO9141_Connect,
        .send_request     = ISO9141_SendRequest,
        .recv_response    = ISO9141_RecvResponse,
    };
    appFx.ctx = (obd_ctx_t){ .pDataLink = &appFx.link, .connectionStatus = true };
    setEcuSupportsAll(&appFx.ctx);
}

void APPFX_PreInitSetUpPlatformSpecific(void)
{
    const uint8_t pidsResp[] = { SID_SHOW_CURRENT_DATA + 0x40u, PID_01_PIDS_SUPPORTED_01_20, 0x08u, 0x00u, 0x00u, 0x00u };

    /* 5-baud init, timed for a tester that starts at t=0: W5 + 10 bits at 5 baud, then W1..W4 */
    appFx.line.timer.timeNow = ISO9141_W5_TIME_MIN + 2000u + ISO9141_W1_TIME_MIN;
    UART_WriteByte(&appFx.line.uart, 0x55u);
    appFx.line.timer.timeNow += ISO9141_W2_TIME_MIN;
    UART_WriteByte(&appFx.line.uart, 0x08u);
    appFx.line.timer.timeNow += ISO9141_W3_TIME_MIN;
    UART_WriteByte(&appFx.line.uart, 0x08u);
    appFx.line.timer.timeNow += 3u * ISO9141_W4_TIME_MIN;
    UART_WriteByte(&appFx.line.uart, (uint8_t)(~TARGET_ADDR));
    appFx.line.timer.timeNow = 0u;

    /* then only $01 answers its PID 00 (PID $05 supported, no next range); the other sids stay silent */
    (void)queueEcuFrame(INIT_CONNECT_END + REQ_DURATION(2u), pidsResp, sizeof(pidsResp));
}

void APPFX_PreRequestSetUpPlatformSpecific(libobd2_sid_t obdSid)
{
    const libobd2_service_t *service = &libobd2Services[obdSid];
    const ecu_libobd2_service_t *answer = NULL;
    const libobd2_data_t *request = NULL;
    uint32_t time = appFx.line.timer.timeNow; /* the tester starts the service now */

    /* the tester sends every request of the service, the simulator answers each with every message back
     * to back; requests the simulator does not answer get nothing */
    for (size_t reqIdx = 0u; (reqIdx < LIBOBD2_MAX_SREQ) && (0u < service->serviceRequests[reqIdx].dataLen); reqIdx++)
    {
        request = &service->serviceRequests[reqIdx];
        answer  = ECU_LibOBD2_GetAnswer(request->data.sid, request->data.param[0]);

        time += REQ_DURATION((uint32_t)request->dataLen);
        for (size_t msgIdx = 0u; (NULL != answer) && (msgIdx < answer->sreqLen); msgIdx++)
        {
            const libobd2_data_t *msg = &answer->serviceRequests.serviceRequests[msgIdx];
            time = queueEcuFrame(time, (const uint8_t *)&msg->data, msg->dataLen);
        }
    }
}
