/* ================================================ INCLUDES =============================================== */
#include "iso9141_neg_test.h"
#include "dl_fixture.h"
#include "datalink.h"
#include "iso9141.h"
#include "statusRetCodes.h"
#include "unity.h"
#include <stddef.h>
#include <stdint.h>

/* ================================================= MACROS ================================================ */
/* ============================================ LOCAL VARIABLES ============================================ */
/* ============================================ GLOBAL VARIABLES =========================================== */
/* ======================================= LOCAL FUNCTION DECLARATIONS ===================================== */
extern obd_status_t ISO9141_Connect_Verify(dataLink_if_t *self); /* OBD2_STATIC: visible under UNIT_TESTS */
/* ======================================== LOCAL FUNCTION DEFINITIONS ===================================== */
/* ================================================ MODULE API ============================================= */
/******************************************************************
 * - brief:       Every public ISO9141 entry point rejects NULL args
 * - description: OBD_ERR_NULL_PTR is returned before anything touches
 *                the line.
 * - steps:
 *     1. Connect(protocol NULL), SendRequest(data NULL),
 *        RecvResponse(resp NULL), RecvResponse(len NULL)
 *     2. All return OBD_ERR_NULL_PTR
 *     3. No time went by on the line
 ******************************************************************/
void test_neg_ISO9141_Api_0(void)
{
    obd_data_t data = {0};
    size_t len = 0u;
    uint32_t start = 0u;

    DLFX_SetUpLine();
    start = DLFX_NowMs();

    /* 1. + 2. */
    TEST_ASSERT_EQUAL_HEX16(OBD_ERR_NULL_PTR, ISO9141_Connect(&dlFx.link, NULL).response);
    TEST_ASSERT_EQUAL_HEX16(OBD_ERR_NULL_PTR, ISO9141_SendRequest(&dlFx.link, NULL, 2u).response);
    TEST_ASSERT_EQUAL_HEX16(OBD_ERR_NULL_PTR, ISO9141_RecvResponse(&dlFx.link, NULL, &len).response);
    TEST_ASSERT_EQUAL_HEX16(OBD_ERR_NULL_PTR, ISO9141_RecvResponse(&dlFx.link, &data, NULL).response);

    /* 3. */
    TEST_ASSERT_UINT32_WITHIN(DLFX_TIME_TOLERANCE_MS, start, DLFX_NowMs());
}

/******************************************************************
 * - brief:       send_request rejects data lengths outside 1..7
 * - description: 0 would underflow in SerializeMessage, 8 would
 *                overrun the frame buffer. A rejected request puts
 *                nothing on the line: no P3 wait, no bytes.
 * - steps:
 *     1. dataLen 0 -> OBD_ERR_INVALID_PARAM
 *     2. dataLen 8 -> OBD_ERR_INVALID_PARAM
 *     3. No time went by on the line
 ******************************************************************/
void test_neg_ISO9141_SendRequest_0(void)
{
    obd_data_t data = { .sid = 0x01u };
    uint32_t start = 0u;

    DLFX_SetUpLine();
    start = DLFX_NowMs();

    /* 1. */
    TEST_ASSERT_EQUAL_HEX16(OBD_ERR_INVALID_PARAM, ISO9141_SendRequest(&dlFx.link, &data, 0u).response);

    /* 2. */
    TEST_ASSERT_EQUAL_HEX16(OBD_ERR_INVALID_PARAM, ISO9141_SendRequest(&dlFx.link, &data, 8u).response);

    /* 3. */
    TEST_ASSERT_UINT32_WITHIN(DLFX_TIME_TOLERANCE_MS, start, DLFX_NowMs());
}

/******************************************************************
 * - brief:       Connect_Verify needs a stored header
 * - description: The connect step fails when init left no header in
 *                the context, and passes once one is there.
 * - steps:
 *     1. Empty header -> OBD_ERR_PROTOCOL_NOT_FOUND
 *     2. Header 68 6A F1 -> OK
 ******************************************************************/
void test_neg_ISO9141_Connect_Verify_0(void)
{
    const header_t headerTester = { .fmt = 0x68u, .trgAddr = 0x6Au, .srcAddr = 0xF1u };

    DLFX_SetUpLine();

    /* 1. */
    dlFx.proto.header = (header_t){0};
    TEST_ASSERT_EQUAL_HEX16(OBD_ERR_PROTOCOL_NOT_FOUND, ISO9141_Connect_Verify(&dlFx.link).response);

    /* 2. */
    dlFx.proto.header = headerTester;
    TEST_ASSERT_EQUAL_HEX16(OBD_STATUS_OK, ISO9141_Connect_Verify(&dlFx.link).response);
}
