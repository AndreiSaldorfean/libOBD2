/* ================================================ INCLUDES =============================================== */
#include "libobd2_pos_test.h"
#include "app_fixture.h"
#include "libobd2.h"
#include "libobd2_services.h"
#include "statusRetCodes.h"
#include "uart_trace.h"
#include "unity.h"
#include <stdint.h>
#include <string.h>

/* ================================================= MACROS ================================================ */
#define COOLANT_TEMP_MIN (-40) /* A - 40 with A = 0x00 */
#define COOLANT_TEMP_MAX 215   /* A - 40 with A = 0xFF */

/* ============================================ LOCAL VARIABLES ============================================ */
/* ============================================ GLOBAL VARIABLES =========================================== */
/* ======================================= LOCAL FUNCTION DECLARATIONS ===================================== */
/* ======================================== LOCAL FUNCTION DEFINITIONS ===================================== */
/* ================================================ MODULE API ============================================= */
/******************************************************************
 * - brief:       Connect to the ECU with LibOBD2_Init
 * - description: The library entry point runs the whole 5-baud init,
 *                binds the data link and reads which sids / PIDs the
 *                ECU supports.
 * - steps:
 *     1. Tester idles W5, then sends 0x33 at 5 baud
 *        ECU: 55 KB1 KB2, then CC after the tester's ~KB2
 *     2. Tester: 68 6A F1 01 00 CS        ECU: 48 6B 12 41 00 A B C D CS
 *        (host_virtual: only PID $05 supported, the other sids silent)
 *     3. LibOBD2_Init reports OK, connect/send/recv are bound
 *     4. The context is connected
 ******************************************************************/
void test_pos_LIBOBD2_Init_0(void)
{
    obd_status_t status = {0};

    APPFX_SetUpConnection(ISO9141);
    APPFX_PreInitSetUpPlatformSpecific();

    /* 1. + 2. */
    UART_TRACE_Begin("test_pos_LIBOBD2_Init_0.vcd");
    status = LibOBD2_Init(&appFx.ctx);
    UART_TRACE_End();

    /* 3. */
    TEST_ASSERT_EQUAL_HEX16(OBD_STATUS_OK, status.response);
    TEST_ASSERT_EQUAL_HEX16(OBD_STATUS_OK, status.timeout);
    TEST_ASSERT_NOT_NULL(appFx.link.connect);
    TEST_ASSERT_NOT_NULL(appFx.link.send_request);
    TEST_ASSERT_NOT_NULL(appFx.link.recv_response);

    /* 4. */
    TEST_ASSERT_TRUE(appFx.ctx.connectionStatus);
}

/******************************************************************
 * - brief:       Read the engine coolant temperature (SID $01 PID $05)
 * - description: A single-message live data request decoded with the
 *                A - 40 formula into an int16_t. The value is the
 *                ECU's, so only its range is checked.
 * - steps:
 *     1. Tester: 68 6A F1 01 05 CS        ECU: 48 6B 12 41 05 A CS
 *     2. The response is an int16_t in -40..215 degC
 ******************************************************************/
void test_pos_LIBOBD2_RequestService_0(void)
{
    uint8_t response[APPFX_RESPONSE_BUF_LEN] = {0};
    size_t responseLen = 0;
    obd_status_t status = {0};
    int16_t temp = 0;

    APPFX_SetUpLine();
    APPFX_PreRequestSetUpPlatformSpecific(OBD_GET_COOLANT_TEMP);

    /* 1. */
    UART_TRACE_Begin("test_pos_LIBOBD2_RequestService_0.vcd");
    status = LibOBD2_RequestService(&appFx.ctx, OBD_GET_COOLANT_TEMP, response, &responseLen);
    UART_TRACE_End();

    /* 2. */
    TEST_ASSERT_EQUAL_HEX16(OBD_STATUS_OK, status.response);
    TEST_ASSERT_EQUAL_HEX16(OBD_STATUS_OK, status.timeout);
    TEST_ASSERT_EQUAL_size_t(sizeof(temp), responseLen);
    memcpy(&temp, response, sizeof(temp));
    TEST_ASSERT_INT16_WITHIN((COOLANT_TEMP_MAX - COOLANT_TEMP_MIN) / 2, (COOLANT_TEMP_MAX + COOLANT_TEMP_MIN) / 2, temp);
}

#if 0 /* TODO(#96): enable once LibOBD2_SetKeepAlive keeps the session open */
/******************************************************************
 * - brief:       The session survives an idle time longer than P3 max
 * - description: The ECU drops the session when it gets no request
 *                for P3 max (5 s). With keep-alive on, the library
 *                sends 01 00 while the line is idle, so a request
 *                after the pause is still answered without a new
 *                5-baud init.
 *                host_virtual: the virtual half must queue the second
 *                answer from the current time instead of rewinding the
 *                clock, and the ECU simulator must drop the session
 *                after P3 max, for this test to mean anything there.
 * - steps:
 *     1. Keep-alive on
 *     2. Tester: 68 6A F1 01 05 CS        ECU: 48 6B 12 41 05 A CS
 *     3. Idle for P3 max + 1 s
 *     4. Tester: 68 6A F1 01 05 CS        ECU: 48 6B 12 41 05 A CS
 *     5. Both requests OK, the context still connected
 ******************************************************************/
void test_pos_LIBOBD2_RequestService_1(void)
{
    uint8_t response[APPFX_RESPONSE_BUF_LEN] = {0};
    size_t responseLen = 0;
    obd_status_t status = {0};

    APPFX_SetUpLine();

    /* 1. */
    TEST_ASSERT_EQUAL_HEX16(OBD_STATUS_OK, LibOBD2_SetKeepAlive(&appFx.ctx, true).response);

    /* 2. */
    APPFX_PreRequestSetUpPlatformSpecific(OBD_GET_COOLANT_TEMP);
    status = LibOBD2_RequestService(&appFx.ctx, OBD_GET_COOLANT_TEMP, response, &responseLen);
    TEST_ASSERT_EQUAL_HEX16(OBD_STATUS_OK, status.response);
    TEST_ASSERT_EQUAL_HEX16(OBD_STATUS_OK, status.timeout);

    /* 3. */
    appFx.tmrIf.pTimingOps->delay_ms(appFx.tmrIf.pTimingHandle, P3_TIME_MAX + 1000u);

    /* 4. */
    APPFX_PreRequestSetUpPlatformSpecific(OBD_GET_COOLANT_TEMP);
    status = LibOBD2_RequestService(&appFx.ctx, OBD_GET_COOLANT_TEMP, response, &responseLen);

    /* 5. */
    TEST_ASSERT_EQUAL_HEX16(OBD_STATUS_OK, status.response);
    TEST_ASSERT_EQUAL_HEX16(OBD_STATUS_OK, status.timeout);
    TEST_ASSERT_TRUE(appFx.ctx.connectionStatus);
    TEST_ASSERT_EQUAL_HEX16(OBD_STATUS_OK, LibOBD2_SetKeepAlive(&appFx.ctx, false).response);
}
#endif /* TODO(#96) */

/******************************************************************
 * - brief:       DTCs are displayed as ISO 15031-5 shows them
 * - description: Bits 15-14 pick P/C/B/U, bits 13-12 the first digit,
 *                the rest are three hex digits (Figure 15).
 * - steps:
 *     1. $0143 -> P0143, $C196 -> U0196, $8123 -> B0123,
 *        $4ABC -> C0ABC, $3FFF -> P3FFF
 ******************************************************************/
void test_pos_LIBOBD2_DtcToString_0(void)
{
    char str[LIBOBD2_DTC_STR_LEN] = {0};

    /* 1. */
    LibOBD2_DtcToString(0x0143u, str);
    TEST_ASSERT_EQUAL_STRING("P0143", str);
    LibOBD2_DtcToString(0xC196u, str);
    TEST_ASSERT_EQUAL_STRING("U0196", str);
    LibOBD2_DtcToString(0x8123u, str);
    TEST_ASSERT_EQUAL_STRING("B0123", str);
    LibOBD2_DtcToString(0x4ABCu, str);
    TEST_ASSERT_EQUAL_STRING("C0ABC", str);
    LibOBD2_DtcToString(0x3FFFu, str);
    TEST_ASSERT_EQUAL_STRING("P3FFF", str);
}
