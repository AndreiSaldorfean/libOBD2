/* ================================================ INCLUDES =============================================== */
#include "port_conformance.h"
#include "timer_pos_test.h"
#include "uart_pos_test.h"
#include "dl_pos_test.h"
#include "libobd2_pos_test.h"
#include "timer_neg_test.h"
#include "uart_neg_test.h"
#include "dl_neg_test.h"
#include "iso9141_neg_test.h"
#include "libobd2_neg_test.h"
#include "libobd2_config.h"
#include "unity.h"

/* ================================================= MACROS ================================================ */
/* ============================================ LOCAL VARIABLES ============================================ */
/* ============================================ GLOBAL VARIABLES =========================================== */
/* ======================================= LOCAL FUNCTION DECLARATIONS ===================================== */
/* ======================================== LOCAL FUNCTION DEFINITIONS ===================================== */
/* ================================================ MODULE API ============================================= */
/* PORT CONFORMANCE ONLY: a test is added here only if it fails when a port is broken and passes on every
 * platform against any ECU (README.md, "What belongs here"). Library tests go to tests/src/unit/.
 *
 * Positive tests (expected use) first, then negative (invalid input); inside each, driver -> datalink -> app,
 * so a platform whose drivers fail shows that before the layers built on them. */
void PORT_RunTests(void)
{

    /*================= POSITIVE TESTS =================*/
    /* ---- DRIVER ---- */
    RUN_TEST(test_pos_TMR_Init_0);
    RUN_TEST(test_pos_TMR_DelayMs_0);
    RUN_TEST(test_pos_TMR_IsTimeoutExpired_0);
    RUN_TEST(test_pos_TMR_StopTimeout_0);
    RUN_TEST(test_pos_UART_WriteByte_0);
    /* ---- DATALINK ---- */
    RUN_TEST(test_pos_DL_Connect_0);
    RUN_TEST(test_pos_DL_SendRecv_0);
    /* ---- APP ---- */
    RUN_TEST(test_pos_LIBOBD2_Init_0);
    RUN_TEST(test_pos_LIBOBD2_RequestService_0);
#ifdef LIBOBD2_SPT_KEEP_ALIVE_SERVICE
    RUN_TEST(test_pos_LIBOBD2_RequestService_1);
#endif /* LIBOBD2_SPT_KEEP_ALIVE_SERVICE */
    RUN_TEST(test_pos_LIBOBD2_DtcToString_0);

    /*================= NEGATIVE TESTS =================*/
    /* ---- DRIVER ---- */
    RUN_TEST(test_neg_TMR_Init_0);
    RUN_TEST(test_neg_TMR_IsTimeoutExpired_0);
    RUN_TEST(test_neg_UART_Init_0);
    RUN_TEST(test_neg_UART_RecvByte_0);
    /* ---- DATALINK ---- */
    RUN_TEST(test_neg_DL_Api_0);
    RUN_TEST(test_neg_DL_Api_1);
    RUN_TEST(test_neg_DL_Api_2);
    RUN_TEST(test_neg_ISO9141_Api_0);
    RUN_TEST(test_neg_ISO9141_SendRequest_0);
    RUN_TEST(test_neg_ISO9141_Connect_Verify_0);
    /* ---- APP ---- */
    RUN_TEST(test_neg_LIBOBD2_Init_0);
    RUN_TEST(test_neg_LIBOBD2_Init_1);
    RUN_TEST(test_neg_LIBOBD2_RequestService_0);
    RUN_TEST(test_neg_LIBOBD2_RequestService_1);
    RUN_TEST(test_neg_LIBOBD2_RequestService_2);
    RUN_TEST(test_neg_LIBOBD2_RequestService_3);
}
