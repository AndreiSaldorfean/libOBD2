/* ================================================ INCLUDES =============================================== */
#include "board_line.h"
#define STM32F4
#include "libopencm3/cm3/nvic.h"
#include "libopencm3/stm32/gpio.h"
#include "libopencm3/stm32/rcc.h"
#include "libopencm3/stm32/timer.h"
#include "libopencm3/stm32/usart.h"

/* ================================================= MACROS ================================================ */
#define BOARD_TIM2_PRESCALER  (83U)    /* 84 MHz timer clock -> 1 MHz: TIM2 counts microseconds */
#define BOARD_TIM3_PRESCALER  (8399U)  /* 84 MHz / 8400 = 10 kHz: the keep-alive periodic timer */

/* ============================================ LOCAL VARIABLES ============================================ */
static uart_ctx_t boardUart =
{
    .usartClk    = RCC_USART1,
    .usartNum    = USART1,
    .baudRate    = 10400,
    .dataBits    = 8,
    .stopBits    = USART_STOPBITS_1,
    .mode        = USART_MODE_TX_RX,
    .parity      = USART_PARITY_NONE,
    .flowControl = USART_FLOWCONTROL_NONE,
    .usartTxPin  = GPIO9,
    .usartRxPin  = GPIO10,
    .gpioRcc     = RCC_GPIOA,
    .gpio        = GPIOA,
};

static const timerCtx_t boardTimer =
{
    .timerClk          = RCC_TIM2,
    .rstTimer          = RST_TIM2,
    .timer             = TIM2,
    .timerPrescaler    = BOARD_TIM2_PRESCALER,
    .event             = TIM_EGR_UG,
    .flag              = TIM_SR_UIF,
#ifdef LIBOBD2_SPT_KEEP_ALIVE_SERVICE
    .periodicTimerClk  = RCC_TIM3,
    .periodicTimer     = TIM3,
    .periodicIrq       = NVIC_TIM3_IRQ,
    .periodicPrescaler = BOARD_TIM3_PRESCALER,
#endif /* LIBOBD2_SPT_KEEP_ALIVE_SERVICE */
};

/* ============================================ GLOBAL VARIABLES =========================================== */
/* ======================================= LOCAL FUNCTION DECLARATIONS ===================================== */
/* ======================================== LOCAL FUNCTION DEFINITIONS ===================================== */
/* ================================================ MODULE API ============================================= */
uart_ctx_t *BOARD_LINE_Uart(void)
{
    return &boardUart;
}

void BOARD_LINE_Timer(timerCtx_t *timer)
{
    *timer = boardTimer;
}
