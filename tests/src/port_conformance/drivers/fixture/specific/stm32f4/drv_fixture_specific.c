/* ================================================ INCLUDES =============================================== */
#include "drv_fixture.h"
#include "board_line.h"
#include "unity.h"

/* ================================================= MACROS ================================================ */
/* ============================================ LOCAL VARIABLES ============================================ */
/* ============================================ GLOBAL VARIABLES =========================================== */
/* ======================================= LOCAL FUNCTION DECLARATIONS ===================================== */
/* ======================================== LOCAL FUNCTION DEFINITIONS ===================================== */
/* ================================================ MODULE API ============================================= */
void DRVFX_SetUpTimer(void)
{
    BOARD_LINE_Timer(&drvFx.timer);
    drvFx.pUart = BOARD_LINE_Uart();
}

void DRVFX_SetUpLine(void)
{
    DRVFX_SetUpTimer();
    TEST_ASSERT_EQUAL(OBD_TMR_OK, TMR_Init(&drvFx.timer));

    /* the port stays open: UART_Init reconfigures it and empties both buffers */
    TEST_ASSERT_TRUE(UART_Init(drvFx.pUart));
}
