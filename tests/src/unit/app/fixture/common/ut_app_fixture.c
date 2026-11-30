/* ================================================ INCLUDES =============================================== */
#include "ut_app_fixture.h"
#include "unity.h"

/* ================================================= MACROS ================================================ */
/* ============================================ LOCAL VARIABLES ============================================ */
static const header_t headerTester = { .fmt = 0x68u, .trgAddr = 0x6Au, .srcAddr = 0xF1u };

/* ============================================ GLOBAL VARIABLES =========================================== */
utAppFixture_t utAppFx;

/* ======================================= LOCAL FUNCTION DECLARATIONS ===================================== */
#ifdef LIBOBD2_SPT_KEEP_ALIVE_SERVICE
static obd_tmr_status_t recordStartPeriodic(void *pHandle, uint32_t period_ms, timing_callback_t callback, void *pUserData);
static obd_tmr_status_t recordStopPeriodic(void *pHandle);
#endif /* LIBOBD2_SPT_KEEP_ALIVE_SERVICE */
static void setUpLine(void);

/* ======================================== LOCAL FUNCTION DEFINITIONS ===================================== */
#ifdef LIBOBD2_SPT_KEEP_ALIVE_SERVICE
static obd_tmr_status_t recordStartPeriodic(void *pHandle, uint32_t period_ms, timing_callback_t callback, void *pUserData)
{
    (void)pHandle;
    utAppFx.startPeriodicCnt++;
    utAppFx.periodMs         = period_ms;
    utAppFx.periodicCb       = callback;
    utAppFx.periodicUserData = pUserData;
    return OBD_TMR_OK;
}

static obd_tmr_status_t recordStopPeriodic(void *pHandle)
{
    (void)pHandle;
    utAppFx.stopPeriodicCnt++;
    return OBD_TMR_OK;
}
#endif /* LIBOBD2_SPT_KEEP_ALIVE_SERVICE */

/* The platform's line, its timer ops with the periodic ops recorded, nothing recorded yet */
static void setUpLine(void)
{
    UTAPPFX_SetUpLinePlatformSpecific();
    TEST_ASSERT_NOT_NULL(utAppFx.tmrIf.pTimingOps);

    utAppFx.tmrOps = *utAppFx.tmrIf.pTimingOps;
#ifdef LIBOBD2_SPT_KEEP_ALIVE_SERVICE
    utAppFx.tmrOps.start_periodic = recordStartPeriodic;
    utAppFx.tmrOps.stop_periodic  = recordStopPeriodic;
#endif /* LIBOBD2_SPT_KEEP_ALIVE_SERVICE */
    utAppFx.tmrIf.pTimingOps = &utAppFx.tmrOps;

    utAppFx.startPeriodicCnt = 0u;
    utAppFx.stopPeriodicCnt  = 0u;
    utAppFx.periodMs         = 0u;
    utAppFx.periodicCb       = NULL;
    utAppFx.periodicUserData = NULL;
}

/* ================================================ MODULE API ============================================= */
void UTAPPFX_SetUpConnected(void)
{
    setUpLine();

    utAppFx.proto = (iso9141_ctx_t){ .header = headerTester, .protocol = ISO9141, .kb1 = 0x08u, .kb2 = 0x08u };
    utAppFx.link  = (dataLink_if_t)
    {
        .pDlHandle     = &utAppFx.proto,
        .pUart         = &utAppFx.uartIf,
        .pTmr          = &utAppFx.tmrIf,
        .connect       = ISO9141_Connect,
        .send_request  = ISO9141_SendRequest,
        .recv_response = ISO9141_RecvResponse,
#ifdef LIBOBD2_SPT_KEEP_ALIVE_SERVICE
        .keep_alive    = ISO9141_KeepAlive,
#endif /* LIBOBD2_SPT_KEEP_ALIVE_SERVICE */
    };
    utAppFx.ctx = (obd_ctx_t){ .pDataLink = &utAppFx.link, .connectionStatus = true };
#ifdef LIBOBD2_SPT_KEEP_ALIVE_SERVICE
    utAppFx.ctx.lastRequestMs = UTAPPFX_NowMs();
#endif /* LIBOBD2_SPT_KEEP_ALIVE_SERVICE */
}

void UTAPPFX_SetUpConnection(void)
{
    setUpLine();

    utAppFx.proto = (iso9141_ctx_t){0};
    utAppFx.link  = (dataLink_if_t){ .pDlHandle = &utAppFx.proto, .pUart = &utAppFx.uartIf, .pTmr = &utAppFx.tmrIf };
    utAppFx.ctx   = (obd_ctx_t){ .pDataLink = &utAppFx.link, .connectionStatus = false };
}

uint32_t UTAPPFX_NowMs(void)
{
    return utAppFx.tmrIf.pTimingOps->get_time_ms(utAppFx.tmrIf.pTimingHandle);
}

void UTAPPFX_EcuAnswersKeepAlive(void)
{
    const obd_data_t answer = { .sid = 0x41u, .param = { 0x00u, 0xBEu, 0x1Fu, 0xA8u, 0x13u } };

    UTAPPFX_EcuAnswers(2u, &answer, 6u);
}

void UTAPPFX_Idle(uint32_t ms)
{
    utAppFx.tmrIf.pTimingOps->delay_ms(utAppFx.tmrIf.pTimingHandle, ms);
}
