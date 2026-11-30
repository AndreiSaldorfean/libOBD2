/* ================================================ INCLUDES =============================================== */
#include "ut_app_fixture.h"
#include "unity.h"
#include <string.h>

/* ================================================= MACROS ================================================ */
#define TIME_STEP     10u            /* virtual ms consumed by every UART poll of the tester */
#define ECU_BYTE_GAP  5u             /* ECU inter-byte time (P1), <= the poll step */
#define HDR_LEN       3u
#define TARGET_ADDR   0x33u          /* 5-baud wake-up address */
#define BITBANG_TIME  (10u * 200u)   /* 10 bits at 5 baud */

/* Virtual time at which the tester is connected after the 5-baud init of UTAPPFX_EcuAnswersInit */
#define INIT_CONNECT_END (ISO9141_W5_TIME_MIN + BITBANG_TIME + ISO9141_W1_TIME_MIN + ISO9141_W2_TIME_MIN + \
                          ISO9141_W3_TIME_MIN + 3u * ISO9141_W4_TIME_MIN + TIME_STEP)

/* Time the tester needs to send a request of 'dataLen' bytes (sid + params): P3 idle, then P4 after each byte */
#define REQ_DURATION(dataLen) (P3_TIME_MIN + (HDR_LEN + (dataLen) + 1u) * P4_TIME_MIN)

/* ============================================ LOCAL VARIABLES ============================================ */
static const header_t headerEcu = { .fmt = 0x48u, .trgAddr = 0x6Bu, .srcAddr = 0x12u };

/* 41 00 BE 1F A8 13: the answer to 01 00 during LibOBD2_Init */
static const obd_data_t pidsAnswer = { .sid = 0x41u, .param = { 0x00u, 0xBEu, 0x1Fu, 0xA8u, 0x13u } };
#define PIDS_ANSWER_LEN 6u

/* ======================================= LOCAL FUNCTION DECLARATIONS ===================================== */
extern uint8_t ISO9141_ComputeChecksum(const header_t *header, const obd_data_t *data, size_t dataLen);

static obd_tmr_status_t keepTimer(void *pHandle);
static bool keepLine(void *handle);
static void lineWriteAt(uint32_t time, uint8_t byte);
static void queueEcuFrame(uint32_t firstByte, const obd_data_t *data, size_t dataLen);

/* timer / UART inits that keep both: DL_Connect would otherwise reset the clock and drop the queued bytes */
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

/* Puts one ECU byte on the line, readable from virtual time 'time' on */
static void lineWriteAt(uint32_t time, uint8_t byte)
{
    const uint32_t now = utAppFx.line.timer.timeNow;

    utAppFx.line.timer.timeNow = time;
    UART_WriteByte(&utAppFx.line.uart, byte);
    utAppFx.line.timer.timeNow = now;
}

/* Queues the ECU frame 48 6B 12 <data> <cs>, its first byte at 'firstByte', the rest ECU_BYTE_GAP apart */
static void queueEcuFrame(uint32_t firstByte, const obd_data_t *data, size_t dataLen)
{
    uint8_t frame[HDR_LEN + sizeof(obd_data_t) + 1u] = {0};
    size_t frameLen = 0u;

    frame[frameLen++] = headerEcu.fmt;
    frame[frameLen++] = headerEcu.trgAddr;
    frame[frameLen++] = headerEcu.srcAddr;
    memcpy(&frame[frameLen], data, dataLen);
    frameLen += dataLen;
    frame[frameLen++] = ISO9141_ComputeChecksum(&headerEcu, data, dataLen);

    for (size_t idx = 0u; idx < frameLen; idx++)
    {
        lineWriteAt(firstByte + (uint32_t)idx * ECU_BYTE_GAP, frame[idx]);
    }
}

/* ================================================ MODULE API ============================================= */
void UTAPPFX_SetUpLinePlatformSpecific(void)
{
    /* clock at 0, empty line */
    utAppFx.line.timer = (virtTmrCtx_t){ .timeStep = TIME_STEP };
    utAppFx.line.uart  = (virtUartLinkCtx_t){ .tmrHandle = &utAppFx.line.timer };
    TEST_ASSERT_TRUE(UART_Init(&utAppFx.line.uart));

    utAppFx.uartIf = (obd_uart_if_t){ .pUartOps = &uartOps, .pUartHandle = &utAppFx.line.uart };
    utAppFx.tmrIf  = (obd_tmr_if_t){ .pTimingOps = &tmrOps, .pTimingHandle = &utAppFx.line.timer };
}

void UTAPPFX_EcuAnswers(size_t requestLen, const obd_data_t *answer, size_t answerLen)
{
    /* the tester starts its request now, the ECU answers P2 min after it */
    queueEcuFrame(utAppFx.line.timer.timeNow + REQ_DURATION((uint32_t)requestLen) + P2_TIME_MIN, answer, answerLen);
}

void UTAPPFX_EcuIsSilent(void)
{
    /* nothing on the line */
}

void UTAPPFX_EcuAnswersInit(void)
{
    uint32_t time = ISO9141_W5_TIME_MIN + BITBANG_TIME + ISO9141_W1_TIME_MIN;

    TEST_ASSERT_EQUAL_UINT32_MESSAGE(0u, utAppFx.line.timer.timeNow, "the 5-baud init is timed from t=0");

    /* the tester starts at t=0: W5, the address at 5 baud, then the ECU answers W1..W4 apart */
    lineWriteAt(time, 0x55u);
    time += ISO9141_W2_TIME_MIN;
    lineWriteAt(time, 0x08u);
    time += ISO9141_W3_TIME_MIN;
    lineWriteAt(time, 0x08u);
    time += 3u * ISO9141_W4_TIME_MIN; /* tester waits W4, sends ~KB2, then the ECU waits W4 */
    lineWriteAt(time, (uint8_t)(~TARGET_ADDR));

    /* then 41 00 to the 01 00 of LibOBD2_ReadSupportedPids; the other sids stay silent */
    queueEcuFrame(INIT_CONNECT_END + REQ_DURATION(2u) + P2_TIME_MIN, &pidsAnswer, PIDS_ANSWER_LEN);
}
