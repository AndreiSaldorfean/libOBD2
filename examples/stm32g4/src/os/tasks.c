/* ================================================ INCLUDES =============================================== */
#include "FreeRTOS.h"
#include "FreeRTOSConfig.h"
#include "SEGGER_RTT.h"
#include "cdc_device.h"
#include "datalink.h"
#include "ecu_libobd2.h"
#include "iso15031_5.h"
#include "iso9141.h"
#include "libobd2_service_requests.h"
#include "task.h"
#include "tasks.h"
#include "init.h"
#include "statusRetCodes.h"
#include "libobd2_uart_port.h"
#include "libobd2_timer_port.h"
#include "libobd2.h"
#include "kwp2000.h"
#include "usbd.h"
#include "utils.h"
#include "ecu_iso9141.h"
#include "libopencm3/cm3/nvic.h"
#include "libopencm3/stm32/g4/timer.h"

/* ================================================= MACROS ================================================ */
#define GPIOC_MODE_REGISTER *(volatile uint32_t*)(uintptr_t)(0x40020800UL)
#define GPIOC_MODER13_SHIFT (26)
#define GPIOC_MODER13_MASK  (0xC000000)
#define GPIOC_OTYPE *(volatile uint32_t*)(uintptr_t)(0x40020800UL + 0x4)
#define TIM2_PRESCALER      169U
#define TIMEOUT_5S (5000U)
/* ============================================ LOCAL VARIABLES ============================================ */
static volatile bool connectionOk = 0;
static timerCtx_t tmrCtx =
{
    .timeout_active    = false,
    .timeout_expired   = false,
    .timeout_callback  = NULL,
    .timeout_user_data = NULL,
    .timeout_start_ms  = 0,
    .timerClk          = RCC_TIM2,
    .rstTimer          = RST_TIM2,
    .timer             = TIM2,
    .timerPrescaler    = TIM2_PRESCALER,
    .event             = TIM_EGR_UG,
    .flag              = TIM_SR_UIF,
#ifdef LIBOBD2_SPT_KEEP_ALIVE_SERVICE
    /* keep-alive periodic timer: the port does the rest */
    .periodicTimerClk  = RCC_TIM3,
    .periodicTimer     = TIM3,
    .periodicIrq       = NVIC_TIM3_IRQ,
    .periodicPrescaler = 16999U,             /* 170 MHz / 17000 = 10 kHz */
#endif /* LIBOBD2_SPT_KEEP_ALIVE_SERVICE */
};

static obd_timing_ops_t timerOps =
{
        .timer_init         = TMR_Init,
        .delay_ms           = TMR_DelayMs,
        .get_time_ms        = TMR_GetTimeMs,
        .is_timeout_expired = TMR_IsTimeoutExpired,
        .start_timeout      = TMR_StartTimeout,
        .stop_timeout       = TMR_StopTimeout,
#ifdef LIBOBD2_SPT_KEEP_ALIVE_SERVICE
        .start_periodic     = TMR_StartPeriodic,
        .stop_periodic      = TMR_StopPeriodic,
#endif /* LIBOBD2_SPT_KEEP_ALIVE_SERVICE */
};

static uart_ctx_t uartCtx =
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

static obd_uart_ops_t transportOps =
{
    .init        = UART_Init,
    .send_byte   = UART_WriteByte,
    .recv_byte   = UART_RecvByte,
    .send_pulse  = UART_SendPulse,
    .switch_mode = UART_SwitchMode,
    .flush_rx    = UART_FlushRx,
};


static iso9141_ctx_t ctx =
{
    .header =
    {
        .fmt     = 0x48,
        .trgAddr = 0x6b,
        .srcAddr = 0x12,
    },
};

static obd_uart_if_t uartIf =
{
    .pUartOps    = &transportOps,
    .pUartHandle = &uartCtx,
};

static obd_tmr_if_t tmrIf =
{
    .pTimingOps    = &timerOps,
    .pTimingHandle = &tmrCtx,
};

static dataLink_if_t dataLink =
{
    .pDlHandle        = &ctx,
    .pUart            = &uartIf,
    .pTmr             = &tmrIf,
    .connect          = ECU_ISO9141_Connect,
    .send_request     = ECU_ISO9141_SendRequest,
    .recv_response    = ECU_ISO9141_RecvResponse
};

static obd_ctx_t libobd2Ctx =
{
    .pDataLink = &dataLink,
    .connectionStatus = 0
};

/* ============================================ GLOBAL VARIABLES =========================================== */
/* ======================================= LOCAL FUNCTION DECLARATIONS ===================================== */
/* ======================================== LOCAL FUNCTION DEFINITIONS ===================================== */
/* ================================================ MODULE API ============================================= */
void TesterTask(void *param)
{
    obd_status_t status;
    dataLink_if_t dataLink;

    (void)param;
    (void)status;

    printf("================== TesterTask ==================\n");

    obd_ctx_t ctx =
    {
        .pDataLink = &dataLink,
        .connectionStatus = 0
    };

    status = LibOBD2_Init(&ctx);
    printf("status= %x\n", status.response);
    printf("timeout= %x\n", status.timeout);

    // obd_data_t request =
    // {
    //     .sid = SID_SHOW_CURRENT_DATA,
    //     .param = {PID_01_COOLANT_TEMP},
    // };
    // obd_data_t response = {0};
    // size_t respLen = 0;
    //
    // for (;;)
    // {
    //     status = LibOBD2_RequestService(&ctx, &request, 1, &response, &respLen);
    //     printf("status= %x\n", status.response);
    //
    //     vTaskDelay(1000/portTICK_PERIOD_MS);
    //
    //     tud_cdc_write_flush();
    //     tud_task();
    // }
}

void EcuTask(void *param)
{
    obd_status_t status;

    (void)param;
    (void)status;

    SEGGER_RTT_printf(0, "hello\r\n");

    printf("================== TesterTask ==================\n");

    while (1)
    {
        if (!connectionOk)
        {
            status = ECU_LibOBD2_Init(&libobd2Ctx);
            if (status.response == 0 && status.timeout == 0)
            {
                printf("Connection successful!\n");
                printf("status= %x\n", status.response);
                printf("timeout= %x\n", status.timeout);
                connectionOk = 1;
            }
        }
        else
        {
            status = ECU_Listen(&libobd2Ctx);
            if (OBD_ERR_COMM_ECU_CONNECTION_CLSD == status.response)
            {
                printf("Connection closed!\n");
                printf("status= %x\n", status.response);
                printf("timeout= %x\n", status.timeout);
                connectionOk = 0;
            }
            printf("status= %x\n", status.response);
            printf("timeout= %x\n", status.timeout);
        }
    }
}
