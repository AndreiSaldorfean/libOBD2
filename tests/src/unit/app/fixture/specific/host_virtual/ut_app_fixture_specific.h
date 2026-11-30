#ifndef UT_APP_FIXTURE_SPECIFIC_H
#define UT_APP_FIXTURE_SPECIFIC_H

/*************************************************************************************************************
 * host_virtual half of the app unit fixture (ut_app_fixture.h): the tester and the ECU share a virtual
 * K-line, driven by a virtual clock that advances on every UART poll.
 *************************************************************************************************************/

/* ================================================ INCLUDES =============================================== */
#include "libobd2_timer_port.h"
#include "libobd2_uart_port.h"

/* ================================================= MACROS ================================================ */
/* ======================================= TYPEDEFS, ENUMS, STRUCTS ======================================== */
typedef struct
{
    virtTmrCtx_t      timer;
    virtUartLinkCtx_t uart;
} utAppFxLine_t;

/* ============================================ INLINE FUNCTIONS =========================================== */
/* ======================================= EXTERN GLOBAL VARIABLES ========================================= */
/* =============================================== MODULE API ============================================== */

#endif /* UT_APP_FIXTURE_SPECIFIC_H */
