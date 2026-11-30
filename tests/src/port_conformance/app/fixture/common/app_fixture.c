/* ================================================ INCLUDES =============================================== */
#include "app_fixture.h"
#include "unity.h"

/* ================================================= MACROS ================================================ */
/* ============================================ LOCAL VARIABLES ============================================ */
/* Protocol context of every data link protocol APPFX_SetUpConnection can start from */
static void *const dlProtoHandles[NUM_SPT_PROTOCOLS] =
{
#ifdef LIBOBD2_SPT_ISO9141
    [ISO9141] = &appFx.proto,
#endif /* LIBOBD2_SPT_ISO9141 */
#ifdef LIBOBD2_SPT_KWP2000
    [KWP2000] = NULL, /* TODO: no app test runs over KWP2000 yet */
#endif /* LIBOBD2_SPT_KWP2000 */
};

/* ============================================ GLOBAL VARIABLES =========================================== */
appFixture_t appFx;

/* ======================================= LOCAL FUNCTION DECLARATIONS ===================================== */
/* ======================================== LOCAL FUNCTION DEFINITIONS ===================================== */
/* ================================================ MODULE API ============================================= */
void APPFX_SetUpLine(void)
{
    APPFX_SetUpLinePlatformSpecific();
    APPFX_ConnectPlatformSpecific();
}

void APPFX_SetUpConnection(uint8_t dlProtocol)
{
    TEST_ASSERT_TRUE_MESSAGE(dlProtocol < (uint8_t)NUM_SPT_PROTOCOLS, "unknown data link protocol");
    TEST_ASSERT_NOT_NULL_MESSAGE(dlProtoHandles[dlProtocol], "no app fixture for this data link protocol");

    APPFX_SetUpLinePlatformSpecific();

    /* nothing is known about the protocol or the ECU before the connect */
    appFx.proto = (iso9141_ctx_t){0};
    appFx.link  = (dataLink_if_t)
    {
        .pDlHandle        = dlProtoHandles[dlProtocol],
        .pUart            = &appFx.uartIf,
        .pTmr             = &appFx.tmrIf,
        .connect          = NULL,
        .send_request     = NULL,
        .recv_response    = NULL,
    };
    appFx.ctx = (obd_ctx_t){ .pDataLink = &appFx.link, .connectionStatus = false };
}
