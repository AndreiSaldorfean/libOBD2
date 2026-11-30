#ifndef UT_APP_FIXTURE_SPECIFIC_H
#define UT_APP_FIXTURE_SPECIFIC_H

/*************************************************************************************************************
 * stm32f4 half of the app unit fixture (ut_app_fixture.h): TIM2 (1 MHz time base) and USART1 behind a
 * K-line transceiver, shared by every suite (board_line.h).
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
} utAppFxLine_t;

/* ============================================ INLINE FUNCTIONS =========================================== */
/* ======================================= EXTERN GLOBAL VARIABLES ========================================= */
/* =============================================== MODULE API ============================================== */

#endif /* UT_APP_FIXTURE_SPECIFIC_H */
