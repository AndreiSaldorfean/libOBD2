/* ================================================ INCLUDES =============================================== */
#include "libobd2_neg_test.h"
#include "app_fixture.h"
#include "libobd2.h"
#include "libobd2_services.h"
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
 * - brief:       LibOBD2_Init rejects a NULL context
 * - description: Init validates its context and fails with
 *                OBD_ERR_NULL_PTR instead of dereferencing NULL.
 * - steps:
 *     1. LibOBD2_Init(NULL) returns OBD_ERR_NULL_PTR
 ******************************************************************/
void test_neg_LIBOBD2_Init_0(void)
{
    /* 1. */
    TEST_ASSERT_EQUAL_HEX16(OBD_ERR_NULL_PTR, LibOBD2_Init(NULL).response);
}

/******************************************************************
 * - brief:       LibOBD2_Init rejects a context without a data link
 * - description: A context whose pDataLink is NULL is refused with
 *                OBD_ERR_NULL_PTR.
 * - steps:
 *     1. LibOBD2_Init on a context with pDataLink NULL returns
 *        OBD_ERR_NULL_PTR
 ******************************************************************/
void test_neg_LIBOBD2_Init_1(void)
{
    obd_ctx_t nullLinkCtx = { .pDataLink = NULL };

    /* 1. */
    TEST_ASSERT_EQUAL_HEX16(OBD_ERR_NULL_PTR, LibOBD2_Init(&nullLinkCtx).response);
}

/******************************************************************
 * - brief:       RequestService rejects a NULL response buffer
 * - description: The output buffer is validated before anything goes
 *                on the line.
 * - steps:
 *     1. RequestService(coolant temp, response NULL) returns
 *        OBD_ERR_NULL_PTR
 ******************************************************************/
void test_neg_LIBOBD2_RequestService_0(void)
{
    size_t responseLen = 0;

    APPFX_SetUpLine();

    /* 1. */
    TEST_ASSERT_EQUAL_HEX16(OBD_ERR_NULL_PTR,
                            LibOBD2_RequestService(&appFx.ctx, OBD_GET_COOLANT_TEMP, NULL, &responseLen).response);
}

/******************************************************************
 * - brief:       RequestService rejects a NULL response length
 * - description: The length output is validated before anything goes
 *                on the line.
 * - steps:
 *     1. RequestService(coolant temp, responseLen NULL) returns
 *        OBD_ERR_NULL_PTR
 ******************************************************************/
void test_neg_LIBOBD2_RequestService_1(void)
{
    uint8_t response[APPFX_RESPONSE_BUF_LEN] = {0};

    APPFX_SetUpLine();

    /* 1. */
    TEST_ASSERT_EQUAL_HEX16(OBD_ERR_NULL_PTR,
                            LibOBD2_RequestService(&appFx.ctx, OBD_GET_COOLANT_TEMP, response, NULL).response);
}

/******************************************************************
 * - brief:       RequestService rejects a NULL context
 * - description: A NULL context is refused before anything goes on
 *                the line.
 * - steps:
 *     1. RequestService(NULL, coolant temp) returns OBD_ERR_NULL_PTR
 *     2. No response data
 ******************************************************************/
void test_neg_LIBOBD2_RequestService_2(void)
{
    uint8_t response[APPFX_RESPONSE_BUF_LEN] = {0};
    size_t responseLen = 0;

    /* 1. */
    TEST_ASSERT_EQUAL_HEX16(OBD_ERR_NULL_PTR,
                            LibOBD2_RequestService(NULL, OBD_GET_COOLANT_TEMP, response, &responseLen).response);

    /* 2. */
    TEST_ASSERT_EQUAL_size_t(0, responseLen);
}

/******************************************************************
 * - brief:       RequestService rejects a context without a link
 * - description: A context whose pDataLink is NULL is refused before
 *                anything goes on the line.
 * - steps:
 *     1. RequestService on a context with pDataLink NULL returns
 *        OBD_ERR_NULL_PTR
 *     2. No response data
 ******************************************************************/
void test_neg_LIBOBD2_RequestService_3(void)
{
    obd_ctx_t noLinkCtx = { .pDataLink = NULL };
    uint8_t response[APPFX_RESPONSE_BUF_LEN] = {0};
    size_t responseLen = 0;

    /* 1. */
    TEST_ASSERT_EQUAL_HEX16(OBD_ERR_NULL_PTR,
                            LibOBD2_RequestService(&noLinkCtx, OBD_GET_COOLANT_TEMP, response, &responseLen).response);

    /* 2. */
    TEST_ASSERT_EQUAL_size_t(0, responseLen);
}
