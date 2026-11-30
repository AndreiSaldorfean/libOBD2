/* ================================================ INCLUDES =============================================== */
#include "dl_neg_test.h"
#include "dl_fixture.h"
#include "datalink.h"
#include "iso9141.h"
#include "statusRetCodes.h"
#include "unity.h"
#include <stddef.h>
#include <stdint.h>

/* ================================================= MACROS ================================================ */
#define LINK_PTRS 6u /* driver pointers of a data link: uart if, uart ops, uart handle, tmr if, timing ops, timing handle */

/* ============================================ LOCAL VARIABLES ============================================ */
/* ============================================ GLOBAL VARIABLES =========================================== */
/* ======================================= LOCAL FUNCTION DECLARATIONS ===================================== */
/* ======================================== LOCAL FUNCTION DEFINITIONS ===================================== */
/* Binds ISO9141 to the link without connecting: the calls under test must refuse before using it */
static void bindIso9141(void)
{
    dlFx.link.connect       = ISO9141_Connect;
    dlFx.link.send_request  = ISO9141_SendRequest;
    dlFx.link.recv_response = ISO9141_RecvResponse;
}

/* ================================================ MODULE API ============================================= */
/******************************************************************
 * - brief:       Every DL entry point rejects a NULL data link
 * - description: NULL links and links without a protocol context are
 *                refused with OBD_ERR_NULL_PTR before touching the line.
 * - steps:
 *     1. Connect/SendRequest/RecvResponse(NULL) -> OBD_ERR_NULL_PTR
 *     2. Same with a link whose pDlHandle is NULL
 *     3. No time went by on the line
 ******************************************************************/
void test_neg_DL_Api_0(void)
{
    obd_data_t data = { .sid = 0x01u };
    size_t len = 0u;
    uint32_t start = 0u;

    DLFX_SetUpLine();
    bindIso9141();
    start = DLFX_NowMs();

    /* 1. */
    TEST_ASSERT_EQUAL_HEX16(OBD_ERR_NULL_PTR, DL_Connect(NULL).response);
    TEST_ASSERT_EQUAL_HEX16(OBD_ERR_NULL_PTR, DL_SendRequest(NULL, &data, 2u).response);
    TEST_ASSERT_EQUAL_HEX16(OBD_ERR_NULL_PTR, DL_RecvResponse(NULL, &data, &len).response);

    /* 2. */
    dlFx.link.pDlHandle = NULL;
    TEST_ASSERT_EQUAL_HEX16(OBD_ERR_NULL_PTR, DL_Connect(&dlFx.link).response);
    TEST_ASSERT_EQUAL_HEX16(OBD_ERR_NULL_PTR, DL_SendRequest(&dlFx.link, &data, 2u).response);
    TEST_ASSERT_EQUAL_HEX16(OBD_ERR_NULL_PTR, DL_RecvResponse(&dlFx.link, &data, &len).response);

    /* 3. */
    TEST_ASSERT_UINT32_WITHIN(DLFX_TIME_TOLERANCE_MS, start, DLFX_NowMs());
}

/******************************************************************
 * - brief:       send/recv before DL_Connect fail cleanly
 * - description: Before a protocol is picked there is nothing to call:
 *                OBD_ERR_NULL_PTR instead of a crash.
 * - steps:
 *     1. Link with no send/recv bound
 *     2. DL_SendRequest and DL_RecvResponse return OBD_ERR_NULL_PTR
 *     3. No time went by on the line
 ******************************************************************/
void test_neg_DL_Api_1(void)
{
    obd_data_t data = { .sid = 0x01u };
    size_t len = 0u;
    uint32_t start = 0u;

    /* 1. */
    DLFX_SetUpLine();
    start = DLFX_NowMs();

    /* 2. */
    TEST_ASSERT_EQUAL_HEX16(OBD_ERR_NULL_PTR, DL_SendRequest(&dlFx.link, &data, 2u).response);
    TEST_ASSERT_EQUAL_HEX16(OBD_ERR_NULL_PTR, DL_RecvResponse(&dlFx.link, &data, &len).response);

    /* 3. */
    TEST_ASSERT_UINT32_WITHIN(DLFX_TIME_TOLERANCE_MS, start, DLFX_NowMs());
}

/******************************************************************
 * - brief:       A link missing a driver pointer is rejected
 * - description: Each of the six driver pointers is removed in turn;
 *                every DL entry point refuses the link with
 *                OBD_ERR_NULL_PTR before anything goes on the line.
 * - steps:
 *     1. Remove uart if / uart ops / uart handle / tmr if / timing ops / timing handle
 *     2. Connect, SendRequest, RecvResponse -> OBD_ERR_NULL_PTR
 ******************************************************************/
void test_neg_DL_Api_2(void)
{
    obd_data_t data = { .sid = 0x01u };
    size_t len = 0u;

    for (uint8_t missing = 0u; missing < LINK_PTRS; missing++)
    {
        /* 1. */
        DLFX_SetUpLine();
        bindIso9141();
        switch (missing)
        {
            case 0u: dlFx.link.pUart              = NULL; break;
            case 1u: dlFx.link.pUart->pUartOps    = NULL; break;
            case 2u: dlFx.link.pUart->pUartHandle = NULL; break;
            case 3u: dlFx.link.pTmr               = NULL; break;
            case 4u: dlFx.link.pTmr->pTimingOps   = NULL; break;
            default: dlFx.link.pTmr->pTimingHandle = NULL; break;
        }

        /* 2. */
        TEST_ASSERT_EQUAL_HEX16(OBD_ERR_NULL_PTR, DL_Connect(&dlFx.link).response);
        TEST_ASSERT_EQUAL_HEX16(OBD_ERR_NULL_PTR, DL_SendRequest(&dlFx.link, &data, 2u).response);
        TEST_ASSERT_EQUAL_HEX16(OBD_ERR_NULL_PTR, DL_RecvResponse(&dlFx.link, &data, &len).response);
    }
}
