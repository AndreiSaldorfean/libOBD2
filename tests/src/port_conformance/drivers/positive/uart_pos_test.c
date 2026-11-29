/* ================================================ INCLUDES =============================================== */
#include "uart_pos_test.h"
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
 * - brief:       A written byte comes back from the K-line
 * - description: The K-line is one wire: the tester receives every
 *                byte it sends (host_virtual: loopback, host_serial:
 *                the adapter's echo).
 * - steps:
 *     1. Write 0x5A
 *     2. It is read back within DRVFX_ECHO_TIMEOUT_MS
 ******************************************************************/
void test_pos_UART_WriteByte_0(void)
{
    uint8_t byte = 0u;
    bool isReceived = false;

    DRVFX_SetUpLine();
    UART_TRACE_Begin("test_pos_UART_WriteByte_0.vcd");

    /* 1. */
    UART_WriteByte(drvFx.pUart, 0x5Au);

    /* 2. */
    isReceived = DRVFX_RecvByteWithin(DRVFX_ECHO_TIMEOUT_MS, &byte);
    UART_TRACE_End();
    TEST_ASSERT_TRUE(isReceived);
    TEST_ASSERT_EQUAL_HEX8(0x5Au, byte);
}
