/* ================================================ INCLUDES =============================================== */
#include "unit.h"
#include "keep_alive_pos_test.h"
#include "keep_alive_neg_test.h"
#include "libobd2_config.h"
#include "unity.h"

/* ================================================= MACROS ================================================ */
/* ============================================ LOCAL VARIABLES ============================================ */
/* ============================================ GLOBAL VARIABLES =========================================== */
/* ======================================= LOCAL FUNCTION DECLARATIONS ===================================== */
/* ======================================== LOCAL FUNCTION DEFINITIONS ===================================== */
/* ================================================ MODULE API ============================================= */
/* Library tests: is the library correct? (README.md). Positive tests first, then negative; inside each,
 * driver -> datalink -> app. */
void UNIT_RunTests(void)
{
#ifdef LIBOBD2_SPT_KEEP_ALIVE_SERVICE
    /*================= POSITIVE TESTS =================*/
    /* ---- APP ---- */
    RUN_TEST(test_pos_LIBOBD2_Init_KeepAlive_0);
    RUN_TEST(test_pos_LIBOBD2_KeepAliveTick_0);
    RUN_TEST(test_pos_LIBOBD2_KeepAliveTick_1);
    RUN_TEST(test_pos_LIBOBD2_KeepAliveTick_2);
    RUN_TEST(test_pos_LIBOBD2_KeepAliveTick_3);
    RUN_TEST(test_pos_LIBOBD2_KeepAliveTick_4);

    /*================= NEGATIVE TESTS =================*/
    /* ---- APP ---- */
    RUN_TEST(test_neg_LIBOBD2_Init_KeepAlive_0);
    RUN_TEST(test_neg_LIBOBD2_KeepAliveTick_0);
    RUN_TEST(test_neg_LIBOBD2_RequestRaw_0);
    RUN_TEST(test_neg_LIBOBD2_StopKeepAlive_0);
#endif /* LIBOBD2_SPT_KEEP_ALIVE_SERVICE */
}
