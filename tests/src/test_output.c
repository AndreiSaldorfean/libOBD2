/* ================================================ INCLUDES =============================================== */
#include "test_output.h"
#include <stdio.h>

#if !defined(TEST_OUTPUT_STDOUT) && !defined(TEST_OUTPUT_RAM) && !defined(TEST_OUTPUT_NONE)
#error "no test output backend: TEST_OUTPUT_STDOUT, TEST_OUTPUT_RAM or TEST_OUTPUT_NONE (tests/CMakeLists.txt)"
#endif

/* ================================================= MACROS ================================================ */
/* ============================================ LOCAL VARIABLES ============================================ */
/* ============================================ GLOBAL VARIABLES =========================================== */
#if defined(TEST_OUTPUT_RAM)
testOutputRam_t testOutputRam;
#endif /* TEST_OUTPUT_RAM */

/* ======================================= LOCAL FUNCTION DECLARATIONS ===================================== */
/* ======================================== LOCAL FUNCTION DEFINITIONS ===================================== */
/* ================================================ MODULE API ============================================= */
/******************************************
* title: TEST_OUTPUT_Start
* brief: Called once by UNITY_BEGIN.
******************************************/
void TEST_OUTPUT_Start(void)
{
#if defined(TEST_OUTPUT_RAM)
    testOutputRam.written = 0U;
#endif /* TEST_OUTPUT_RAM */
}

/******************************************
* title: TEST_OUTPUT_Char
* brief: One character of the Unity output, to the selected backend.
******************************************/
void TEST_OUTPUT_Char(int c)
{
#if defined(TEST_OUTPUT_STDOUT)
    (void)putchar(c);
#elif defined(TEST_OUTPUT_RAM)
    testOutputRam.buf[testOutputRam.written % TEST_OUTPUT_RAM_SIZE] = (char)c;
    testOutputRam.written++;
#else /* TEST_OUTPUT_NONE */
    (void)c;
#endif
}

/******************************************
* title: TEST_OUTPUT_Flush
* brief: Called by Unity after each line.
******************************************/
void TEST_OUTPUT_Flush(void)
{
#if defined(TEST_OUTPUT_STDOUT)
    (void)fflush(stdout);
#endif /* TEST_OUTPUT_STDOUT */
}

/******************************************
* title: TEST_OUTPUT_Complete
* brief: Called once by UNITY_END.
******************************************/
void TEST_OUTPUT_Complete(void)
{
    TEST_OUTPUT_Flush();
}
