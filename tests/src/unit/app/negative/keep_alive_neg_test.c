/* ================================================ INCLUDES =============================================== */
#include "keep_alive_neg_test.h"
#include "ut_app_fixture.h"
#include "libobd2.h"
#include "statusRetCodes.h"
#include "unity.h"
#include <stdint.h>

#ifdef LIBOBD2_SPT_KEEP_ALIVE_SERVICE
/* ================================================= MACROS ================================================ */
/* ============================================ LOCAL VARIABLES ============================================ */
/* ============================================ GLOBAL VARIABLES =========================================== */
/* ======================================= LOCAL FUNCTION DECLARATIONS ===================================== */
/* ======================================== LOCAL FUNCTION DEFINITIONS ===================================== */
/* ================================================ MODULE API ============================================= */
/******************************************************************
 * - brief:       A failed LibOBD2_Init leaves the keep-alive stopped
 * - steps:
 *     1. The ECU answers nothing
 *     2. LibOBD2_Init fails, the context is not connected
 *     3. stop_periodic once, start_periodic never, the line given back
 ******************************************************************/
void test_neg_LIBOBD2_Init_KeepAlive_0(void)
{
    obd_status_t status = {0};

    UTAPPFX_SetUpConnection();

    /* 1. */
    UTAPPFX_EcuIsSilent();

    /* 2. */
    status = LibOBD2_Init(&utAppFx.ctx);
    TEST_ASSERT_NOT_EQUAL_HEX16(OBD_STATUS_OK, status.response);
    TEST_ASSERT_FALSE(utAppFx.ctx.connectionStatus);

    /* 3. */
    TEST_ASSERT_EQUAL_UINT32(1u, utAppFx.stopPeriodicCnt);
    TEST_ASSERT_EQUAL_UINT32(0u, utAppFx.startPeriodicCnt);
    TEST_ASSERT_EQUAL_UINT8(0u, utAppFx.ctx.userBusy);
}

/******************************************************************
 * - brief:       No answer to the keep-alive: the session is lost
 * - steps:
 *     1. Line idle for LIBOBD2_KEEP_ALIVE_IDLE_MS, the ECU answers nothing
 *     2. Tick: Tester: 68 6A F1 01 00 CS    ECU: -
 *     3. The context is not connected, the tick gave the line back
 ******************************************************************/
void test_neg_LIBOBD2_KeepAliveTick_0(void)
{
    UTAPPFX_SetUpConnected();

    /* 1. */
    UTAPPFX_Idle(LIBOBD2_KEEP_ALIVE_IDLE_MS);
    UTAPPFX_EcuIsSilent();

    /* 2. */
    LibOBD2_KeepAliveTick(&utAppFx.ctx);

    /* 3. */
    TEST_ASSERT_FALSE(utAppFx.ctx.connectionStatus);
    TEST_ASSERT_EQUAL_UINT8(0u, utAppFx.ctx.tickBusy);
}

/******************************************************************
 * - brief:       Requests after a lost session are refused
 * - description: Every request path reports OBD_ERR_NOT_INITIALIZED
 *                until LibOBD2_Init connects again, without touching
 *                the line.
 * - steps:
 *     1. Context not connected (the keep-alive got no answer)
 *     2. LibOBD2_RequestRaw and LibOBD2_RequestSupportedTids report
 *        OBD_ERR_NOT_INITIALIZED, the line given back
 ******************************************************************/
void test_neg_LIBOBD2_RequestRaw_0(void)
{
    const obd_data_t request = { .sid = 0x01u, .param = { 0x00u } };
    libobd2_data_t answer = {0};
    size_t answerCnt = 0u;
    uint32_t supported = 0u;
    obd_status_t status = {0};

    UTAPPFX_SetUpConnected();

    /* 1. */
    utAppFx.ctx.connectionStatus = false;

    /* 2. */
    status = LibOBD2_RequestRaw(&utAppFx.ctx, &request, 2u, &answer, 1u, &answerCnt);
    TEST_ASSERT_EQUAL_HEX16(OBD_ERR_NOT_INITIALIZED, status.response);
    TEST_ASSERT_EQUAL_UINT32(0u, answerCnt);

    status = LibOBD2_RequestSupportedTids(&utAppFx.ctx, 0x06u, 0x00u, 0x00u, &supported);
    TEST_ASSERT_EQUAL_HEX16(OBD_ERR_NOT_INITIALIZED, status.response);
    TEST_ASSERT_EQUAL_UINT8(0u, utAppFx.ctx.userBusy);
}

/******************************************************************
 * - brief:       LibOBD2_StopKeepAlive rejects a missing context
 * - steps:
 *     1. NULL context, then a context without a data link
 *     2. Both report OBD_ERR_NULL_PTR
 ******************************************************************/
void test_neg_LIBOBD2_StopKeepAlive_0(void)
{
    obd_ctx_t ctx = {0};

    /* 1. + 2. */
    TEST_ASSERT_EQUAL_HEX16(OBD_ERR_NULL_PTR, LibOBD2_StopKeepAlive(NULL).response);
    TEST_ASSERT_EQUAL_HEX16(OBD_ERR_NULL_PTR, LibOBD2_StopKeepAlive(&ctx).response);
}
#endif /* LIBOBD2_SPT_KEEP_ALIVE_SERVICE */
