/* ================================================ INCLUDES =============================================== */
#include "target_test_fixtures.h"
#include "port_conformance.h"
#include "unit.h"
#include "unity.h"

/* ================================================= MACROS ================================================ */
/* ============================================ LOCAL VARIABLES ============================================ */
/* ============================================ GLOBAL VARIABLES =========================================== */
/* ======================================= LOCAL FUNCTION DECLARATIONS ===================================== */
/* ======================================== LOCAL FUNCTION DEFINITIONS ===================================== */
/* ================================================ MODULE API ============================================= */
void targetSetUp()
{
}

void targetTearDown()
{
}

void targetPreTestsInit()
{
}

/* Traces land in test_results/ (uart_trace.h) */
int targetRunTests(void)
{
    UNITY_BEGIN();
    PORT_RunTests();
    UNIT_RunTests();
    return UNITY_END();
}
