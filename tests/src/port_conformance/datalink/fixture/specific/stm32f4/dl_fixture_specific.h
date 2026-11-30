#ifndef DL_FIXTURE_SPECIFIC_H
#define DL_FIXTURE_SPECIFIC_H

/*************************************************************************************************************
 * stm32f4 half of the datalink fixture (dl_fixture.h): TIM2 (1 MHz time base), USART1 behind a K-line
 * transceiver shared by every layer (board_line.h) and a real ECU behind it.
 *************************************************************************************************************/

/* ================================================ INCLUDES =============================================== */
#include "libobd2_timer_port.h"
#include "libobd2_uart_port.h"

/* ================================================= MACROS ================================================ */
#define DLFX_TIME_TOLERANCE_MS 1u /* busy-wait on the 1 MHz TIM2 counter */

/* ======================================= TYPEDEFS, ENUMS, STRUCTS ======================================== */
typedef struct
{
    timerCtx_t   timer;
    uart_ctx_t *pUart;
} dlFxLine_t;

/* ============================================ INLINE FUNCTIONS =========================================== */
/* ======================================= EXTERN GLOBAL VARIABLES ========================================= */
/* =============================================== MODULE API ============================================== */

#endif /* DL_FIXTURE_SPECIFIC_H */
