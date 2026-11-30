/* ================================================ INCLUDES =============================================== */
#include "target_test_fixtures.h"
#include "serial_line.h"
#include "app_fixture.h"
#include "port_conformance.h"
#include "unit.h"
#include "unity.h"
#include <stdio.h>
#include <stdlib.h>

/* ================================================= MACROS ================================================ */
/* ============================================ LOCAL VARIABLES ============================================ */
/* ============================================ GLOBAL VARIABLES =========================================== */
/* ======================================= LOCAL FUNCTION DECLARATIONS ===================================== */
/* ======================================== LOCAL FUNCTION DEFINITIONS ===================================== */
/* ================================================ MODULE API ============================================= */
void targetSetUp()
{
}

/* The app suite's keep-alive thread must not run into the next test: the datalink and driver tests use the
 * same adapter without the app's handshake */
void targetTearDown()
{
#ifdef LIBOBD2_SPT_KEEP_ALIVE_SERVICE
    (void)TMR_StopPeriodic(&appFx.line.timer);
#endif /* LIBOBD2_SPT_KEEP_ALIVE_SERVICE */
}

/* Every test needs the adapter: without it the run stops before the first test */
void targetPreTestsInit()
{
    if (!SERIAL_LINE_Open())
    {
        fprintf(stderr, "no K-line adapter on %s (set " SERIAL_LINE_PORT_ENV ")\n", SERIAL_LINE_PortName());
        exit(EXIT_FAILURE);
    }
}

int targetRunTests(void)
{
    UNITY_BEGIN();
    PORT_RunTests();
    UNIT_RunTests();
    return UNITY_END();
}
