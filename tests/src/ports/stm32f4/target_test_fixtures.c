/* ================================================ INCLUDES =============================================== */
#include "target_test_fixtures.h"
#include "app_fixture.h"
#include "board_line.h"
#include "init.h"
#include "port_conformance.h"
#include "unit.h"
#include "unity.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdint.h>

/* ================================================= MACROS ================================================ */
/* ======================================= TYPEDEFS, ENUMS, STRUCTS ======================================== */
/* Result counters of the run, readable with the debugger. The whole Unity output: the USB console with
 * LOGGING=ON, else the RAM buffer (TEST_OUTPUT=auto/ram): python3 scripts/target_test_log.py test.elf --wait */
typedef struct
{
    volatile uint32_t done;      /* 1 once every test ran */
    volatile uint32_t tests;
    volatile uint32_t failures;
    volatile uint32_t ignored;
} stm32TestResult_t;

#define TEST_TASK_STACK_WORDS (3000U) /* 12 KB of the 20 KB FreeRTOS heap: Unity, fixtures, response buffers */

/* ============================================ LOCAL VARIABLES ============================================ */
/* ============================================ GLOBAL VARIABLES =========================================== */
stm32TestResult_t stm32TestResult;

/* ======================================= LOCAL FUNCTION DECLARATIONS ===================================== */
static void TestTask(void *param);
/* ======================================== LOCAL FUNCTION DEFINITIONS ===================================== */
/******************************************
* title: TestTask
* brief: Runs both suites, then keeps the result readable.
******************************************/
static void TestTask(void *param)
{
    (void)param;

    UNITY_BEGIN();
    PORT_RunTests();
    UNIT_RunTests();
    (void)UNITY_END();

    stm32TestResult.tests    = Unity.NumberOfTests;
    stm32TestResult.failures = Unity.TestFailures;
    stm32TestResult.ignored  = Unity.TestIgnores;
    stm32TestResult.done     = 1U;

    /* Nothing to return to on a target: stay here, the result stays readable */
    for (;;)
    {
    }
}

/* ================================================ MODULE API ============================================= */
void targetSetUp()
{
}

/* The app suite's keep-alive tick must not run into the next test: the datalink and driver tests use the
 * same USART1 without the app's handshake */
void targetTearDown()
{
#ifdef LIBOBD2_SPT_KEEP_ALIVE_SERVICE
    (void)TMR_StopPeriodic(&appFx.line.timer);
#endif /* LIBOBD2_SPT_KEEP_ALIVE_SERVICE */
}

/* 84 MHz clock (and the USB console with LOGGING), then the K-line */
void targetPreTestsInit()
{
    sysInit();
    (void)UART_Init(BOARD_LINE_Uart());
}

/* The tests run in a FreeRTOS task. The library and the ports need no OS, but the startup code does
 * (LOGGING: the print mutex): a FreeRTOS critical section used before the scheduler starts leaves BASEPRI
 * raised until it runs, which masks the keep-alive's lowest-priority TIM3 interrupt for the whole run.
 * Where the Unity output goes: TEST_OUTPUT (tests/src/test_output.h). The USB console waits until a
 * terminal opens it. */
int targetRunTests(void)
{
    if (pdPASS == xTaskCreate(TestTask, "Tests", TEST_TASK_STACK_WORDS, NULL, tskIDLE_PRIORITY + 1U, NULL))
    {
        vTaskStartScheduler();
    }

    /* Only reached when the task or the scheduler could not start */
    for (;;)
    {
    }

    return 1;
}
