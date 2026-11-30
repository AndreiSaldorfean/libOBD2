#ifndef UT_APP_FIXTURE_SPECIFIC_H
#define UT_APP_FIXTURE_SPECIFIC_H

/*************************************************************************************************************
 * host_serial half of the app unit fixture (ut_app_fixture.h): the host monotonic clock and the K-line
 * adapter shared by every suite (serial_line.h).
 *************************************************************************************************************/

/* ================================================ INCLUDES =============================================== */
#include "libobd2_timer_port.h"
#include "libobd2_uart_port.h"

/* ================================================= MACROS ================================================ */
/* ======================================= TYPEDEFS, ENUMS, STRUCTS ======================================== */
typedef struct
{
    serialTmrCtx_t   timer;
    serialUartCtx_t *pUart;
} utAppFxLine_t;

/* ============================================ INLINE FUNCTIONS =========================================== */
/* ======================================= EXTERN GLOBAL VARIABLES ========================================= */
/* =============================================== MODULE API ============================================== */

#endif /* UT_APP_FIXTURE_SPECIFIC_H */
