/* ================================================ INCLUDES =============================================== */
#include "uart_neg_test.h"
#include "drv_fixture.h"
#include "uart_trace.h"
#include "unity.h"
#include <stdint.h>

/* ================================================= MACROS ================================================ */
/* ============================================ LOCAL VARIABLES ============================================ */
/* ============================================ GLOBAL VARIABLES =========================================== */
/* ======================================= LOCAL FUNCTION DECLARATIONS ===================================== */
/* ======================================== LOCAL FUNCTION DEFINITIONS ===================================== */
/* ================================================ MODULE API ============================================= */
/******************************************************************
 * - brief:       UART_Init rejects a NULL context
 * - description: The port validates its context instead of writing
 *                through NULL.
 * - steps:
 *     1. UART_Init(NULL) returns false
 ******************************************************************/
void test_neg_UART_Init_0(void)
{
    /* 1. */
    TEST_ASSERT_FALSE(UART_Init(NULL));
}

/******************************************************************
 * - brief:       An idle line has nothing to read
 * - description: Right after UART_Init nobody has sent anything, so
 *                every read comes back empty.
 * - steps:
 *     1. Idle line
 *     2. Nothing is read within DRVFX_ECHO_TIMEOUT_MS
 ******************************************************************/
void test_neg_UART_RecvByte_0(void)
{
    uint8_t byte = 0u;
    bool isReceived = false;

    /* 1. */
    DRVFX_SetUpLine();
    UART_TRACE_Begin("test_neg_UART_RecvByte_0.vcd");

    /* 2. */
    isReceived = DRVFX_RecvByteWithin(DRVFX_ECHO_TIMEOUT_MS, &byte);
    UART_TRACE_End();
    TEST_ASSERT_FALSE(isReceived);
}
