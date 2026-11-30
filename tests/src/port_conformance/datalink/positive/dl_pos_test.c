/* ================================================ INCLUDES =============================================== */
#include "dl_pos_test.h"
#include "dl_fixture.h"
#include "datalink.h"
#include "statusRetCodes.h"
#include "uart_trace.h"
#include "unity.h"
#include <stddef.h>

/* ================================================= MACROS ================================================ */
/* ============================================ LOCAL VARIABLES ============================================ */
/* ============================================ GLOBAL VARIABLES =========================================== */
/* ======================================= LOCAL FUNCTION DECLARATIONS ===================================== */
/* ======================================== LOCAL FUNCTION DEFINITIONS ===================================== */
/* ================================================ MODULE API ============================================= */
/******************************************************************
 * - brief:       Connect to the ECU through DL_Connect
 * - description: The common datalink tries the supported protocols
 *                and binds the link to the one whose init the ECU
 *                answers.
 * - steps:
 *     1. Tester idles W5, then sends 0x33 at 5 baud
 *        ECU: 55 KB1 KB2, then CC after the tester's ~KB2
 *        (host_virtual: KB 08 08)
 *     2. DL_Connect reports OK
 *     3. connect/send/recv are bound and a header is stored
 ******************************************************************/
void test_pos_DL_Connect_0(void)
{
    obd_status_t status = {0};

    DLFX_SetUpLine();
    DLFX_PreConnectSetUpPlatformSpecific();

    /* 1. + 2. */
    UART_TRACE_Begin("test_pos_DL_Connect_0.vcd");
    status = DL_Connect(&dlFx.link);
    UART_TRACE_End();
    TEST_ASSERT_EQUAL_HEX16(OBD_STATUS_OK, status.response);
    TEST_ASSERT_EQUAL_HEX16(OBD_STATUS_OK, status.timeout);

    /* 3. */
    TEST_ASSERT_NOT_NULL(dlFx.link.connect);
    TEST_ASSERT_NOT_NULL(dlFx.link.send_request);
    TEST_ASSERT_NOT_NULL(dlFx.link.recv_response);
    TEST_ASSERT_NOT_EQUAL_HEX8(0x00u, dlFx.proto.header.fmt);
}

/******************************************************************
 * - brief:       Send a request and read the ECU's answer
 * - description: "PIDs supported [01-20]" is answered by every OBD2
 *                ECU; the data link hands back the data part only.
 * - steps:
 *     1. Tester: 68 6A F1 01 00 CS
 *     2. ECU:    48 6B 12 41 00 A B C D CS
 *     3. DL_RecvResponse returns 41 00 A B C D
 ******************************************************************/
void test_pos_DL_SendRecv_0(void)
{
    const obd_data_t request = { .sid = 0x01u, .param = { 0x00u } };
    obd_data_t resp = {0};
    size_t respLen = 0u;
    obd_status_t status = {0};

    DLFX_SetUpConnectedLine();
    DLFX_PreRequestSetUpPlatformSpecific(&request, 2u);

    /* 1. */
    UART_TRACE_Begin("test_pos_DL_SendRecv_0.vcd");
    status = DL_SendRequest(&dlFx.link, &request, 2u);
    TEST_ASSERT_EQUAL_HEX16(OBD_STATUS_OK, status.response);
    TEST_ASSERT_EQUAL_HEX16(OBD_STATUS_OK, status.timeout);

    /* 2. */
    status = DL_RecvResponse(&dlFx.link, &resp, &respLen);
    UART_TRACE_End();
    TEST_ASSERT_EQUAL_HEX16(OBD_STATUS_OK, status.response);
    TEST_ASSERT_EQUAL_HEX16(OBD_STATUS_OK, status.timeout);

    /* 3. */
    TEST_ASSERT_EQUAL_size_t(6u, respLen);
    TEST_ASSERT_EQUAL_HEX8(0x41u, resp.sid);
    TEST_ASSERT_EQUAL_HEX8(0x00u, resp.param[0]);
}
