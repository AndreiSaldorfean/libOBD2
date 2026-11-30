/* ================================================ INCLUDES =============================================== */
#include "drv_fixture.h"
#include "unity.h"

/* ================================================= MACROS ================================================ */
/* ============================================ LOCAL VARIABLES ============================================ */
static virtUartLinkCtx_t virtUart;

/* ============================================ GLOBAL VARIABLES =========================================== */
/* ======================================= LOCAL FUNCTION DECLARATIONS ===================================== */
/* ======================================== LOCAL FUNCTION DEFINITIONS ===================================== */
/* ================================================ MODULE API ============================================= */
void DRVFX_SetUpTimer(void)
{
    drvFx.timer = (virtTmrCtx_t){0};
    drvFx.pUart = &virtUart;
}

void DRVFX_SetUpLine(void)
{
    DRVFX_SetUpTimer();
    TEST_ASSERT_EQUAL(OBD_TMR_OK, TMR_Init(&drvFx.timer));
    drvFx.timer.timeStep = DRVFX_TIME_STEP; /* TMR_Init clears it */

    virtUart = (virtUartLinkCtx_t){ .tmrHandle = &drvFx.timer };
    TEST_ASSERT_TRUE(UART_Init(drvFx.pUart));
}
