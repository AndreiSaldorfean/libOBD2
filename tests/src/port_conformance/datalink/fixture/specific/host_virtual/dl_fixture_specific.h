#ifndef DL_FIXTURE_SPECIFIC_H
#define DL_FIXTURE_SPECIFIC_H

/*************************************************************************************************************
 * host_virtual half of the datalink fixture (dl_fixture.h): the tester and the ECU share a virtual K-line,
 * driven by a virtual clock that advances DLFX_TIME_STEP on every UART poll.
 *************************************************************************************************************/

/* ================================================ INCLUDES =============================================== */
#include "libobd2_timer_port.h"
#include "libobd2_uart_port.h"

/* ================================================= MACROS ================================================ */
#define DLFX_TIME_TOLERANCE_MS 0u /* the virtual clock only moves when told to */

/* ======================================= TYPEDEFS, ENUMS, STRUCTS ======================================== */
typedef struct
{
    virtTmrCtx_t      timer;
    virtUartLinkCtx_t uart;
} dlFxLine_t;

/* ============================================ INLINE FUNCTIONS =========================================== */
/* ======================================= EXTERN GLOBAL VARIABLES ========================================= */
/* =============================================== MODULE API ============================================== */

#endif /* DL_FIXTURE_SPECIFIC_H */
