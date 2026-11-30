#ifndef DRV_FIXTURE_SPECIFIC_H
#define DRV_FIXTURE_SPECIFIC_H

/*************************************************************************************************************
 * host_virtual half of the driver fixture (drv_fixture.h): a virtual clock that advances DRVFX_TIME_STEP on
 * every UART poll, and a loopback K-line.
 *************************************************************************************************************/

/* ================================================ INCLUDES =============================================== */
#include "libobd2_timer_port.h"
#include "libobd2_uart_port.h"

/* ================================================= MACROS ================================================ */
#define DRVFX_TIME_STEP         10u /* virtual ms consumed by every UART poll */
#define DRVFX_TIME_TOLERANCE_MS 0u  /* the virtual clock only moves when told to */

/* ======================================= TYPEDEFS, ENUMS, STRUCTS ======================================== */
typedef struct
{
    virtTmrCtx_t       timer;
    virtUartLinkCtx_t *pUart;
} drvFxLine_t;

/* ============================================ INLINE FUNCTIONS =========================================== */
/* ======================================= EXTERN GLOBAL VARIABLES ========================================= */
/* =============================================== MODULE API ============================================== */

#endif /* DRV_FIXTURE_SPECIFIC_H */
