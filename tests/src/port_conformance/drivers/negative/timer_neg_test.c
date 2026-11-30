/* ================================================ INCLUDES =============================================== */
#include "timer_neg_test.h"
#include "drv_fixture.h"
#include "statusRetCodes.h"
#include "unity.h"

/* ================================================= MACROS ================================================ */
/* ============================================ LOCAL VARIABLES ============================================ */
/* ============================================ GLOBAL VARIABLES =========================================== */
/* ======================================= LOCAL FUNCTION DECLARATIONS ===================================== */
/* ======================================== LOCAL FUNCTION DEFINITIONS ===================================== */
/* ================================================ MODULE API ============================================= */
/******************************************************************
 * - brief:       TMR_Init rejects a NULL timer context
 * - description: The port validates its context instead of writing
 *                through NULL.
 * - steps:
 *     1. TMR_Init(NULL) returns OBD_TMR_ERR_INVALID_ARG
 ******************************************************************/
void test_neg_TMR_Init_0(void)
{
    /* 1. */
    TEST_ASSERT_EQUAL(OBD_TMR_ERR_INVALID_ARG, TMR_Init(NULL));
}

/******************************************************************
 * - brief:       A timeout that was never started never expires
 * - description: Right after TMR_Init no timeout is armed, however
 *                long the clock runs.
 * - steps:
 *     1. TMR_Init, no TMR_StartTimeout
 *     2. Not expired DRVFX_DELAY_MS later
 ******************************************************************/
void test_neg_TMR_IsTimeoutExpired_0(void)
{
    /* 1. */
    DRVFX_SetUpTimer();
    TEST_ASSERT_EQUAL(OBD_TMR_OK, TMR_Init(&drvFx.timer));

    /* 2. */
    TMR_DelayMs(&drvFx.timer, DRVFX_DELAY_MS);
    TEST_ASSERT_FALSE(TMR_IsTimeoutExpired(&drvFx.timer));
}
