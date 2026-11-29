/* ================================================ INCLUDES =============================================== */
#include "drv_fixture.h"

/* ================================================= MACROS ================================================ */
/* ============================================ LOCAL VARIABLES ============================================ */
/* ============================================ GLOBAL VARIABLES =========================================== */
drvFxLine_t drvFx;

/* ======================================= LOCAL FUNCTION DECLARATIONS ===================================== */
/* ======================================== LOCAL FUNCTION DEFINITIONS ===================================== */
/* ================================================ MODULE API ============================================= */
bool DRVFX_RecvByteWithin(uint32_t timeoutMs, uint8_t *byte)
{
    const uint32_t start = TMR_GetTimeMs(&drvFx.timer);
    bool isReceived = false;

    while (!isReceived && ((TMR_GetTimeMs(&drvFx.timer) - start) <= timeoutMs))
    {
        isReceived = (OBD_UART_RX_OK == UART_RecvByte(drvFx.pUart, byte));
    }

    return isReceived;
}
