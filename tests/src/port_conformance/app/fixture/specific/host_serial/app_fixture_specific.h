#ifndef APP_FIXTURE_SPECIFIC_H
#define APP_FIXTURE_SPECIFIC_H

/*************************************************************************************************************
 * host_serial half of the app fixture (app_fixture.h): the host monotonic clock, the K-line adapter shared
 * by every layer (serial_line.h) and a real ECU behind it.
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
} appFxLine_t;

/* ============================================ INLINE FUNCTIONS =========================================== */
/* ======================================= EXTERN GLOBAL VARIABLES ========================================= */
/* =============================================== MODULE API ============================================== */

#endif /* APP_FIXTURE_SPECIFIC_H */
