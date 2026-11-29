#ifndef DRV_FIXTURE_SPECIFIC_H
#define DRV_FIXTURE_SPECIFIC_H

/*************************************************************************************************************
 * host_serial half of the driver fixture (drv_fixture.h): the host monotonic clock and the K-line adapter
 * shared by every layer (serial_line.h).
 *************************************************************************************************************/

/* ================================================ INCLUDES =============================================== */
#include "libobd2_timer_port.h"
#include "libobd2_uart_port.h"

/* ================================================= MACROS ================================================ */
#define DRVFX_TIME_TOLERANCE_MS 5u /* scheduling jitter of the host */

/* ======================================= TYPEDEFS, ENUMS, STRUCTS ======================================== */
typedef struct
{
    serialTmrCtx_t   timer;
    serialUartCtx_t *pUart;
} drvFxLine_t;

/* ============================================ INLINE FUNCTIONS =========================================== */
/* ======================================= EXTERN GLOBAL VARIABLES ========================================= */
/* =============================================== MODULE API ============================================== */

#endif /* DRV_FIXTURE_SPECIFIC_H */
