#ifndef BOARD_LINE_H
#define BOARD_LINE_H

/*************************************************************************************************************
 * The one K-line of an stm32f4 test run, shared by the fixtures of every layer and suite: USART1 (PA9 TX,
 * PA10 RX) behind a K-line transceiver, a real ECU on the other side. Every fixture gets its own timer
 * context on the same hardware: TIM2 the free-running time base (started once, shared), TIM3 the keep-alive
 * periodic timer (one context at a time, TMR_StartPeriodic refuses a second one).
 *************************************************************************************************************/

/* ================================================ INCLUDES =============================================== */
#include "libobd2_timer_port.h"
#include "libobd2_uart_port.h"

/* ================================================= MACROS ================================================ */
/* ======================================= TYPEDEFS, ENUMS, STRUCTS ======================================== */
/* ============================================ INLINE FUNCTIONS =========================================== */
/* ======================================= EXTERN GLOBAL VARIABLES ========================================= */
/* =============================================== MODULE API ============================================== */
/* The board's USART1 context */
uart_ctx_t *BOARD_LINE_Uart(void);

/* A cleared timer context on the board's TIM2 / TIM3, not initialised yet (TMR_Init) */
void BOARD_LINE_Timer(timerCtx_t *timer);

#endif /* BOARD_LINE_H */
