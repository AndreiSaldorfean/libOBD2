#ifndef APP_FIXTURE_SPECIFIC_H
#define APP_FIXTURE_SPECIFIC_H

/*************************************************************************************************************
 * host_virtual half of the app fixture (app_fixture.h): the tester and the ECU simulator share a virtual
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
} appFxLine_t;

/* ============================================ INLINE FUNCTIONS =========================================== */
/* ======================================= EXTERN GLOBAL VARIABLES ========================================= */
/* =============================================== MODULE API ============================================== */

#endif /* APP_FIXTURE_SPECIFIC_H */
