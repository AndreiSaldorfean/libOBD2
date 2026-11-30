#ifndef APP_FIXTURE_SPECIFIC_H
#define APP_FIXTURE_SPECIFIC_H

/*************************************************************************************************************
 * stm32f4 half of the app fixture (app_fixture.h): TIM2 (1 MHz time base), USART1 behind a K-line
 * transceiver shared by every layer (board_line.h) and a real ECU behind it.
 *************************************************************************************************************/

/* ================================================ INCLUDES =============================================== */
#include "libobd2_timer_port.h"
#include "libobd2_uart_port.h"

/* ================================================= MACROS ================================================ */
/* ======================================= TYPEDEFS, ENUMS, STRUCTS ======================================== */
typedef struct
{
    timerCtx_t   timer;
    uart_ctx_t *pUart;
} appFxLine_t;

/* ============================================ INLINE FUNCTIONS =========================================== */
/* ======================================= EXTERN GLOBAL VARIABLES ========================================= */
/* =============================================== MODULE API ============================================== */

#endif /* APP_FIXTURE_SPECIFIC_H */
