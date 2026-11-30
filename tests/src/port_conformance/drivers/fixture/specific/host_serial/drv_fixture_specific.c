/* ================================================ INCLUDES =============================================== */
#include "drv_fixture.h"
#include "serial_line.h"
#include "unity.h"

/* ================================================= MACROS ================================================ */
/* ============================================ LOCAL VARIABLES ============================================ */
/* ============================================ GLOBAL VARIABLES =========================================== */
/* ======================================= LOCAL FUNCTION DECLARATIONS ===================================== */
/* ======================================== LOCAL FUNCTION DEFINITIONS ===================================== */
/* ================================================ MODULE API ============================================= */
void DRVFX_SetUpTimer(void)
{
    drvFx.timer = (serialTmrCtx_t){0};
    drvFx.pUart = SERIAL_LINE_Uart();
}

void DRVFX_SetUpLine(void)
{
    DRVFX_SetUpTimer();
    TEST_ASSERT_EQUAL(OBD_TMR_OK, TMR_Init(&drvFx.timer));

    /* the port stays open: UART_Init reconfigures it and empties both buffers */
    TEST_ASSERT_TRUE(UART_Init(drvFx.pUart));
}
