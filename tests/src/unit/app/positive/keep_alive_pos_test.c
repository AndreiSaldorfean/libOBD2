/* ================================================ INCLUDES =============================================== */
#include "keep_alive_pos_test.h"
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
 * - brief:       LibOBD2_Init starts the keep-alive
 * - description: Once connected, the library hands LibOBD2_KeepAliveTick
 *                to the port's start_periodic, every
 *                LIBOBD2_KEEP_ALIVE_TICK_MS, with the context. A tick
 *                that might still run from an earlier session is
 *                stopped first.
 * - steps:
 *     1. The ECU answers the 5-baud init and 01 00
 *     2. LibOBD2_Init reports OK, the context is connected
 *     3. stop_periodic once, then start_periodic once with the tick,
 *        LIBOBD2_KEEP_ALIVE_TICK_MS and the context
 *     4. The protocol's keep-alive is bound to the link
 ******************************************************************/
void test_pos_LIBOBD2_Init_KeepAlive_0(void)
{
    obd_status_t status = {0};

    UTAPPFX_SetUpConnection();

    /* 1. */
    UTAPPFX_EcuAnswersInit();

    /* 2. */
    status = LibOBD2_Init(&utAppFx.ctx);
    TEST_ASSERT_EQUAL_HEX16(OBD_STATUS_OK, status.response);
    TEST_ASSERT_EQUAL_HEX16(OBD_STATUS_OK, status.timeout);
    TEST_ASSERT_TRUE(utAppFx.ctx.connectionStatus);

    /* 3. */
    TEST_ASSERT_EQUAL_UINT32(1u, utAppFx.stopPeriodicCnt);
    TEST_ASSERT_EQUAL_UINT32(1u, utAppFx.startPeriodicCnt);
    TEST_ASSERT_EQUAL_UINT32(LIBOBD2_KEEP_ALIVE_TICK_MS, utAppFx.periodMs);
    TEST_ASSERT_TRUE(LibOBD2_KeepAliveTick == utAppFx.periodicCb);
    TEST_ASSERT_EQUAL_PTR(&utAppFx.ctx, utAppFx.periodicUserData);

    /* 4. */
    TEST_ASSERT_NOT_NULL(utAppFx.link.keep_alive);
    TEST_ASSERT_EQUAL_UINT8(0u, utAppFx.ctx.userBusy);
}

/******************************************************************
 * - brief:       An idle line gets the keep-alive request
 * - description: After LIBOBD2_KEEP_ALIVE_IDLE_MS without a request the
 *                tick sends 01 00 and the session stays open.
 * - steps:
 *     1. Line idle for LIBOBD2_KEEP_ALIVE_IDLE_MS
 *     2. Tick: Tester: 68 6A F1 01 00 CS    ECU: 48 6B 12 41 00 ... CS
 *     3. Still connected, the idle time restarts after the exchange,
 *        the tick gave the line back
 ******************************************************************/
void test_pos_LIBOBD2_KeepAliveTick_0(void)
{
    uint32_t tickStart = 0u;

    UTAPPFX_SetUpConnected();

    /* 1. */
    UTAPPFX_Idle(LIBOBD2_KEEP_ALIVE_IDLE_MS);

    /* 2. */
    UTAPPFX_EcuAnswersKeepAlive();
    tickStart = UTAPPFX_NowMs();
    LibOBD2_KeepAliveTick(&utAppFx.ctx);

    /* 3. */
    TEST_ASSERT_TRUE(utAppFx.ctx.connectionStatus);
    TEST_ASSERT_TRUE(utAppFx.ctx.lastRequestMs > tickStart);
    TEST_ASSERT_EQUAL_UINT8(0u, utAppFx.ctx.tickBusy);
}

/******************************************************************
 * - brief:       No keep-alive before the line was idle long enough
 * - steps:
 *     1. Line idle for less than LIBOBD2_KEEP_ALIVE_IDLE_MS
 *     2. Tick: nothing is sent (the idle time does not restart)
 *     3. Still connected
 ******************************************************************/
void test_pos_LIBOBD2_KeepAliveTick_1(void)
{
    uint32_t lastRequest = 0u;

    UTAPPFX_SetUpConnected();
    lastRequest = utAppFx.ctx.lastRequestMs;

    /* 1. */
    UTAPPFX_Idle(LIBOBD2_KEEP_ALIVE_IDLE_MS / 2u);

    /* 2. */
    LibOBD2_KeepAliveTick(&utAppFx.ctx);
    TEST_ASSERT_EQUAL_UINT32(lastRequest, utAppFx.ctx.lastRequestMs);

    /* 3. */
    TEST_ASSERT_TRUE(utAppFx.ctx.connectionStatus);
}

/******************************************************************
 * - brief:       The tick skips while a request owns the line
 * - description: The tick never waits: it sees the request's flag and
 *                returns (the request resets P3 anyway).
 * - steps:
 *     1. Line idle for LIBOBD2_KEEP_ALIVE_IDLE_MS, a request owns it
 *     2. Tick: nothing is sent, the tick gave the line back
 *     3. Still connected
 ******************************************************************/
void test_pos_LIBOBD2_KeepAliveTick_2(void)
{
    uint32_t lastRequest = 0u;

    UTAPPFX_SetUpConnected();
    lastRequest = utAppFx.ctx.lastRequestMs;

    /* 1. */
    UTAPPFX_Idle(LIBOBD2_KEEP_ALIVE_IDLE_MS);
    utAppFx.ctx.userBusy = 1u;

    /* 2. */
    LibOBD2_KeepAliveTick(&utAppFx.ctx);
    TEST_ASSERT_EQUAL_UINT32(lastRequest, utAppFx.ctx.lastRequestMs);
    TEST_ASSERT_EQUAL_UINT8(0u, utAppFx.ctx.tickBusy);

    /* 3. */
    TEST_ASSERT_TRUE(utAppFx.ctx.connectionStatus);
    utAppFx.ctx.userBusy = 0u;
}

/******************************************************************
 * - brief:       A request restarts the idle time
 * - steps:
 *     1. Line idle for LIBOBD2_KEEP_ALIVE_IDLE_MS
 *     2. Request: Tester: 68 6A F1 06 00 CS    ECU: 48 6B 12 46 00 00 80 00 00 00 CS
 *     3. Tick right after: nothing is sent, the request gave the line back
 ******************************************************************/
void test_pos_LIBOBD2_KeepAliveTick_3(void)
{
    const obd_data_t answer = { .sid = 0x46u, .param = { 0x00u, 0x00u, 0x80u, 0x00u, 0x00u, 0x00u } };
    uint32_t supported = 0u;
    uint32_t lastRequest = 0u;
    obd_status_t status = {0};

    UTAPPFX_SetUpConnected();

    /* 1. */
    UTAPPFX_Idle(LIBOBD2_KEEP_ALIVE_IDLE_MS);

    /* 2. */
    UTAPPFX_EcuAnswers(2u, &answer, 7u);
    status = LibOBD2_RequestSupportedTids(&utAppFx.ctx, 0x06u, 0x00u, 0x00u, &supported);
    TEST_ASSERT_EQUAL_HEX16(OBD_STATUS_OK, status.response);
    TEST_ASSERT_EQUAL_HEX16(OBD_STATUS_OK, status.timeout);
    lastRequest = utAppFx.ctx.lastRequestMs;
    TEST_ASSERT_TRUE(lastRequest > LIBOBD2_KEEP_ALIVE_IDLE_MS);

    /* 3. */
    LibOBD2_KeepAliveTick(&utAppFx.ctx);
    TEST_ASSERT_EQUAL_UINT32(lastRequest, utAppFx.ctx.lastRequestMs);
    TEST_ASSERT_EQUAL_UINT8(0u, utAppFx.ctx.userBusy);
    TEST_ASSERT_TRUE(utAppFx.ctx.connectionStatus);
}

/******************************************************************
 * - brief:       No keep-alive without a session
 * - description: After the session was lost the tick does nothing until
 *                LibOBD2_Init connects again.
 * - steps:
 *     1. Context not connected, line idle for LIBOBD2_KEEP_ALIVE_IDLE_MS
 *     2. Tick: nothing is sent
 ******************************************************************/
void test_pos_LIBOBD2_KeepAliveTick_4(void)
{
    uint32_t lastRequest = 0u;

    UTAPPFX_SetUpConnected();
    lastRequest = utAppFx.ctx.lastRequestMs;

    /* 1. */
    utAppFx.ctx.connectionStatus = false;
    UTAPPFX_Idle(LIBOBD2_KEEP_ALIVE_IDLE_MS);

    /* 2. */
    LibOBD2_KeepAliveTick(&utAppFx.ctx);
    TEST_ASSERT_EQUAL_UINT32(lastRequest, utAppFx.ctx.lastRequestMs);
    TEST_ASSERT_FALSE(utAppFx.ctx.connectionStatus);
}
#endif /* LIBOBD2_SPT_KEEP_ALIVE_SERVICE */
