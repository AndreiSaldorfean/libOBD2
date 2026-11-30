#ifndef DRV_FIXTURE_H
#define DRV_FIXTURE_H

/*************************************************************************************************************
 * Timer and UART of the platform for the driver tests (positive/ and negative/), the same on every platform.
 * The tests call the port API (TMR_*, UART_*) directly on drvFx.timer and drvFx.pUart.
 *
 * The platform half (specific/<platform>/drv_fixture_specific.*) provides drvFxLine_t,
 * DRVFX_TIME_TOLERANCE_MS and the functions marked "platform half" below:
 *   - host_virtual: virtual clock, loopback K-line
 *   - host_serial:  host monotonic clock, the USB K-line adapter (its echo is the loopback)
 *************************************************************************************************************/

/* ================================================ INCLUDES =============================================== */
#include "libobd2_timer_port.h"
#include "libobd2_uart_port.h"
#include "drv_fixture_specific.h"
#include <stdbool.h>
#include <stdint.h>

/* ================================================= MACROS ================================================ */
#define DRVFX_DELAY_MS       50u /* delay / timeout the timer tests use */
#define DRVFX_ECHO_TIMEOUT_MS 50u /* longest a byte written takes to come back */

/* ======================================= TYPEDEFS, ENUMS, STRUCTS ======================================== */
/* ============================================ INLINE FUNCTIONS =========================================== */
/* ======================================= EXTERN GLOBAL VARIABLES ========================================= */
extern drvFxLine_t drvFx;

/* =============================================== MODULE API ============================================== */
/* ---------------------------------------------- common half --------------------------------------------- */

/* Reads one byte, waiting at most 'timeoutMs' on drvFx.timer. False when none came. */
bool DRVFX_RecvByteWithin(uint32_t timeoutMs, uint8_t *byte);

/* ---------------------------------------------- platform half ------------------------------------------- */

/* drvFx.timer cleared, not initialised yet (the test calls TMR_Init) */
void DRVFX_SetUpTimer(void);

/* drvFx.timer initialised, drvFx.pUart initialised: idle line, nothing to read */
void DRVFX_SetUpLine(void);

#endif /* DRV_FIXTURE_H */
