/* ================================================ INCLUDES =============================================== */
#include "timer_pos_test.h"
#include "drv_fixture.h"
#include "statusRetCodes.h"
#include "unity.h"
#include <stdint.h>

/* ================================================= MACROS ================================================ */
/* ============================================ LOCAL VARIABLES ============================================ */
/* ============================================ GLOBAL VARIABLES =========================================== */
/* ======================================= LOCAL FUNCTION DECLARATIONS ===================================== */
/* ======================================== LOCAL FUNCTION DEFINITIONS ===================================== */
/* ================================================ MODULE API ============================================= */
/******************************************************************
 * - brief:       TMR_Init starts the clock at 0
 * - description: The millisecond time base the library reads counts
 *                from TMR_Init.
 * - steps:
 *     1. TMR_Init returns OBD_TMR_OK
 *     2. TMR_GetTimeMs is 0 (within DRVFX_TIME_TOLERANCE_MS)
 ******************************************************************/
void test_pos_TMR_Init_0(void)
{
    DRVFX_SetUpTimer();

    /* 1. */
    TEST_ASSERT_EQUAL(OBD_TMR_OK, TMR_Init(&drvFx.timer));

    /* 2. */
    TEST_ASSERT_UINT32_WITHIN(DRVFX_TIME_TOLERANCE_MS, 0u, TMR_GetTimeMs(&drvFx.timer));
}

/******************************************************************
 * - brief:       TMR_DelayMs waits for the delay asked for
 * - description: Every K-line timing (P3, W1..W5) is a delay, so it
 *                must not be shorter than asked.
 * - steps:
 *     1. TMR_DelayMs(DRVFX_DELAY_MS)
 *     2. The clock moved DRVFX_DELAY_MS, at most
 *        DRVFX_TIME_TOLERANCE_MS more
 ******************************************************************/
void test_pos_TMR_DelayMs_0(void)
{
    uint32_t start = 0u;
    uint32_t elapsed = 0u;

    DRVFX_SetUpTimer();
    TEST_ASSERT_EQUAL(OBD_TMR_OK, TMR_Init(&drvFx.timer));
    start = TMR_GetTimeMs(&drvFx.timer);

    /* 1. */
    TMR_DelayMs(&drvFx.timer, DRVFX_DELAY_MS);

    /* 2. */
    elapsed = TMR_GetTimeMs(&drvFx.timer) - start;
    TEST_ASSERT_GREATER_OR_EQUAL_UINT32(DRVFX_DELAY_MS, elapsed);
    TEST_ASSERT_LESS_OR_EQUAL_UINT32(DRVFX_DELAY_MS + DRVFX_TIME_TOLERANCE_MS, elapsed);
}

/******************************************************************
 * - brief:       A timeout expires after its deadline, not before
 * - description: P2 max and the byte timeouts are polled with
 *                TMR_IsTimeoutExpired.
 * - steps:
 *     1. TMR_StartTimeout(DRVFX_DELAY_MS) returns OBD_TMR_OK
 *     2. Not expired right after the start
 *     3. Expired once DRVFX_DELAY_MS + 10 ms have passed
 ******************************************************************/
void test_pos_TMR_IsTimeoutExpired_0(void)
{
    DRVFX_SetUpTimer();
    TEST_ASSERT_EQUAL(OBD_TMR_OK, TMR_Init(&drvFx.timer));

    /* 1. */
    TEST_ASSERT_EQUAL(OBD_TMR_OK, TMR_StartTimeout(&drvFx.timer, DRVFX_DELAY_MS, NULL, NULL));

    /* 2. */
    TEST_ASSERT_FALSE(TMR_IsTimeoutExpired(&drvFx.timer));

    /* 3. */
    TMR_DelayMs(&drvFx.timer, DRVFX_DELAY_MS + 10u);
    TEST_ASSERT_TRUE(TMR_IsTimeoutExpired(&drvFx.timer));
}

/******************************************************************
 * - brief:       A stopped timeout never expires
 * - description: The library stops P2 max once the answer is in; a
 *                stale timeout must not end the next read.
 * - steps:
 *     1. Start a DRVFX_DELAY_MS timeout
 *     2. TMR_StopTimeout returns OBD_TMR_OK
 *     3. Still not expired DRVFX_DELAY_MS + 10 ms later
 ******************************************************************/
void test_pos_TMR_StopTimeout_0(void)
{
    DRVFX_SetUpTimer();
    TEST_ASSERT_EQUAL(OBD_TMR_OK, TMR_Init(&drvFx.timer));

    /* 1. */
    TEST_ASSERT_EQUAL(OBD_TMR_OK, TMR_StartTimeout(&drvFx.timer, DRVFX_DELAY_MS, NULL, NULL));

    /* 2. */
    TEST_ASSERT_EQUAL(OBD_TMR_OK, TMR_StopTimeout(&drvFx.timer));

    /* 3. */
    TMR_DelayMs(&drvFx.timer, DRVFX_DELAY_MS + 10u);
    TEST_ASSERT_FALSE(TMR_IsTimeoutExpired(&drvFx.timer));
}
