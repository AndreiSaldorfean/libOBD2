#ifndef DRV_FIXTURE_SPECIFIC_H
#define DRV_FIXTURE_SPECIFIC_H

/*************************************************************************************************************
 * stm32f4 half of the driver fixture (drv_fixture.h): TIM2 (1 MHz time base) and USART1 behind a K-line
 * transceiver, shared by every layer (board_line.h).
 *************************************************************************************************************/

/* ================================================ INCLUDES =============================================== */
#include "libobd2_timer_port.h"
#include "libobd2_uart_port.h"

/* ================================================= MACROS ================================================ */
#define DRVFX_TIME_TOLERANCE_MS 1u /* busy-wait on the 1 MHz TIM2 counter */

/* ======================================= TYPEDEFS, ENUMS, STRUCTS ======================================== */
typedef struct
{
    timerCtx_t   timer;
    uart_ctx_t *pUart;
} drvFxLine_t;

/* ============================================ INLINE FUNCTIONS =========================================== */
/* ======================================= EXTERN GLOBAL VARIABLES ========================================= */
/* =============================================== MODULE API ============================================== */

#endif /* DRV_FIXTURE_SPECIFIC_H */
