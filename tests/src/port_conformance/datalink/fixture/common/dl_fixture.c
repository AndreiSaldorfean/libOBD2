/* ================================================ INCLUDES =============================================== */
#include "dl_fixture.h"

/* ================================================= MACROS ================================================ */
/* ============================================ LOCAL VARIABLES ============================================ */
/* ============================================ GLOBAL VARIABLES =========================================== */
dlFixture_t dlFx;

/* ======================================= LOCAL FUNCTION DECLARATIONS ===================================== */
/* ======================================== LOCAL FUNCTION DEFINITIONS ===================================== */
/* ================================================ MODULE API ============================================= */
void DLFX_SetUpLine(void)
{
    DLFX_SetUpLinePlatformSpecific();

    /* nothing is known about the protocol or the ECU before the connect */
    dlFx.proto = (iso9141_ctx_t){0};
    dlFx.link  = (dataLink_if_t)
    {
        .pDlHandle        = &dlFx.proto,
        .pUart            = &dlFx.uartIf,
        .pTmr             = &dlFx.tmrIf,
        .connect          = NULL,
        .send_request     = NULL,
        .recv_response    = NULL,
    };
}

void DLFX_SetUpConnectedLine(void)
{
    DLFX_SetUpLinePlatformSpecific();
    DLFX_ConnectPlatformSpecific();
}

uint32_t DLFX_NowMs(void)
{
    return dlFx.tmrIf.pTimingOps->get_time_ms(dlFx.tmrIf.pTimingHandle);
}
