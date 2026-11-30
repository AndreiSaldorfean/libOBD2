/* ================================================ INCLUDES =============================================== */
#include "target_test_fixtures.h"
#include "serial_line.h"
#include "port_conformance.h"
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

void targetTearDown()
{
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
    return PORT_RunTests();
}
