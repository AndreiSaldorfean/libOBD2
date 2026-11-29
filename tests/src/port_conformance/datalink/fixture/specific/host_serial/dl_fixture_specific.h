#ifndef DL_FIXTURE_SPECIFIC_H
#define DL_FIXTURE_SPECIFIC_H

/*************************************************************************************************************
 * host_serial half of the datalink fixture (dl_fixture.h): the host monotonic clock, the K-line adapter
 * shared by every layer (serial_line.h) and a real ECU behind it.
 *************************************************************************************************************/

/* ================================================ INCLUDES =============================================== */
#include "libobd2_timer_port.h"
#include "libobd2_uart_port.h"

/* ================================================= MACROS ================================================ */
#define DLFX_TIME_TOLERANCE_MS 5u /* scheduling jitter of the host */

/* ======================================= TYPEDEFS, ENUMS, STRUCTS ======================================== */
typedef struct
{
    serialTmrCtx_t   timer;
    serialUartCtx_t *pUart;
} dlFxLine_t;

/* ============================================ INLINE FUNCTIONS =========================================== */
/* ======================================= EXTERN GLOBAL VARIABLES ========================================= */
/* =============================================== MODULE API ============================================== */

#endif /* DL_FIXTURE_SPECIFIC_H */
