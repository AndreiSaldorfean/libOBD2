#ifndef TEST_OUTPUT_H
#define TEST_OUTPUT_H

/*************************************************************************************************************
 * Test output forwarder: where the Unity output of a test run goes. One backend is compiled in, picked by the
 * build with TEST_OUTPUT (tests/CMakeLists.txt, e.g. scripts/gen.py --app tests --set TEST_OUTPUT=ram):
 *
 *   auto    (default) stdout on hosts and on a target built with LOGGING=ON, ram on a target without
 *   stdout  putchar: the terminal on hosts, the USB CDC console on stm32 (its _write, needs LOGGING=ON)
 *   ram     a ring buffer in RAM, testOutputRam, for a target without a console:
 *           python3 scripts/target_test_log.py <test.elf> prints it over the debug probe
 *   none    dropped
 *
 * A new backend (SWO, a spare UART, semihosting...): one more TEST_OUTPUT_<NAME> branch in test_output.c and
 * its name in the TEST_OUTPUT check of tests/CMakeLists.txt.
 *************************************************************************************************************/

/* ================================================ INCLUDES =============================================== */
#include <stdint.h>

/* ================================================= MACROS ================================================ */
#ifndef TEST_OUTPUT_RAM_SIZE
#define TEST_OUTPUT_RAM_SIZE (8192U) /* ram backend: the last TEST_OUTPUT_RAM_SIZE characters are kept */
#endif

/* ======================================= TYPEDEFS, ENUMS, STRUCTS ======================================== */
/* ram backend: buf is a ring, written counts every character ever written (buf[written % size] is next) */
typedef struct
{
    volatile uint32_t written;
    char buf[TEST_OUTPUT_RAM_SIZE];
} testOutputRam_t;

/* ============================================ INLINE FUNCTIONS =========================================== */
/* ======================================= EXTERN GLOBAL VARIABLES ========================================= */
#if defined(TEST_OUTPUT_RAM)
extern testOutputRam_t testOutputRam;
#endif /* TEST_OUTPUT_RAM */

/* =============================================== MODULE API ============================================== */
void TEST_OUTPUT_Start(void);
void TEST_OUTPUT_Char(int c);
void TEST_OUTPUT_Flush(void);
void TEST_OUTPUT_Complete(void);

#endif /* TEST_OUTPUT_H */
