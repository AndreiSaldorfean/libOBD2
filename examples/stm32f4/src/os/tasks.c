/* ================================================ INCLUDES =============================================== */
#include "FreeRTOS.h"
#include "FreeRTOSConfig.h"
#include "cdc_device.h"
#include "datalink.h"
#include "ecu_libobd2.h"
#include "iso15031_5.h"
#include "iso9141.h"
#include "libobd2_service_requests.h"
#include "libobd2_services.h"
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
#include "libopencm3/stm32/f4/timer.h"
#include <stdio.h>
#include <string.h>

/* ================================================= MACROS ================================================ */
#define TIM2_PRESCALER      83U

/* TesterTask */
#define TESTER_READ_PERIOD_MS   (10000U) /* between two coolant reads: longer than P3 max, only the keep-alive
                                          * keeps the session open in between */
#define TESTER_WATCH_STEP_MS    (100U)   /* how often the idle tester looks for keep-alive traffic */
#define TESTER_RESP_BUF_LEN     (8U)

/* Tester output on the USB CDC console. Without LOGGING it is compiled out: no printf, no USB, nothing that
 * could hold the tester up while the ECU answers. */
#if defined(LOGGING)
#define TESTER_LOG(...)         printf(__VA_ARGS__)
#else
#define TESTER_LOG(...)         ((void)0)
#endif /* LOGGING */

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
    .periodicPrescaler = 8399U,              /* 84 MHz / 8400 = 10 kHz */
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

/* Tester side (TesterTask): the same USART1 / TIM2 / TIM3 as the ECU side, main() runs only one of the two
 * tasks. The protocol context starts empty: ISO9141_Connect fills in the header from the ECU's keywords. */
static iso9141_ctx_t testerProto;

static dataLink_if_t testerDataLink =
{
    .pDlHandle = &testerProto,
    .pUart     = &uartIf,
    .pTmr      = &tmrIf,
};

static obd_ctx_t testerCtx =
{
    .pDataLink        = &testerDataLink,
    .connectionStatus = false,
};

/* ============================================ GLOBAL VARIABLES =========================================== */
/* ======================================= LOCAL FUNCTION DECLARATIONS ===================================== */
static void Tester_Connect(void);
static bool Tester_ReadCoolant(void);
static void Tester_WatchKeepAlive(uint32_t ms, uint32_t *keepAlives);
/* ======================================== LOCAL FUNCTION DEFINITIONS ===================================== */
/******************************************
* title: Tester_Connect
* brief: LibOBD2_Init until it succeeds; it also starts the keep-alive tick
*        (TIM3). After a failure the ECU gets P3 max to drop any session
*        before the next 5-baud init.
******************************************/
static void Tester_Connect(void)
{
    obd_status_t status = {0};

    for (;;)
    {
        TESTER_LOG("[%7lu ms] connecting (5-baud init, ~2.5 s)...\n", (unsigned long)TMR_GetTimeMs(&tmrCtx));
        status = LibOBD2_Init(&testerCtx);
        if ((OBD_STATUS_OK == status.response) && (OBD_STATUS_OK == status.timeout))
        {
            TESTER_LOG("[%7lu ms] connected, keep-alive every %u ms of idle line\n",
                       (unsigned long)TMR_GetTimeMs(&tmrCtx), (unsigned)LIBOBD2_KEEP_ALIVE_IDLE_MS);
            break;
        }

        TESTER_LOG("[%7lu ms] connect failed: response=0x%04x timeout=0x%04x\n",
                   (unsigned long)TMR_GetTimeMs(&tmrCtx), status.response, status.timeout);
        vTaskDelay(pdMS_TO_TICKS(P3_TIME_MAX));
    }
}

/******************************************
* title: Tester_ReadCoolant
* brief: Reads $01 $05 and prints it in degC (A - 40, an int16_t).
******************************************/
static bool Tester_ReadCoolant(void)
{
    uint8_t response[TESTER_RESP_BUF_LEN] = {0};
    size_t responseLen = 0;
    obd_status_t status = {0};
    int16_t temp = 0;
    bool ok = false;

    status = LibOBD2_RequestService(&testerCtx, OBD_GET_COOLANT_TEMP, response, &responseLen);
    ok = (OBD_STATUS_OK == status.response) && (OBD_STATUS_OK == status.timeout) && (sizeof(temp) == responseLen);
    if (ok)
    {
        memcpy(&temp, response, sizeof(temp));
        TESTER_LOG("[%7lu ms] coolant temp %d degC\n", (unsigned long)TMR_GetTimeMs(&tmrCtx), (int)temp);
    }
    else
    {
        TESTER_LOG("[%7lu ms] coolant temp failed: response=0x%04x timeout=0x%04x\n",
                   (unsigned long)TMR_GetTimeMs(&tmrCtx), status.response, status.timeout);
    }

    return ok;
}

/******************************************
* title: Tester_WatchKeepAlive
* brief: Stays idle for ms and reports every keep-alive meanwhile: the
*        tester sends nothing, so each change of lastRequestMs is the TIM3
*        tick's $01 00. Returns early when the session is lost.
******************************************/
static void Tester_WatchKeepAlive(uint32_t ms, uint32_t *keepAlives)
{
    uint32_t lastSeen = testerCtx.lastRequestMs;

    for (uint32_t waited = 0U; (waited < ms) && testerCtx.connectionStatus; waited += TESTER_WATCH_STEP_MS)
    {
        vTaskDelay(pdMS_TO_TICKS(TESTER_WATCH_STEP_MS));

        if (testerCtx.lastRequestMs != lastSeen)
        {
            lastSeen = testerCtx.lastRequestMs;
            (*keepAlives)++;
            TESTER_LOG("[%7lu ms] keep-alive #%lu answered\n", (unsigned long)lastSeen, (unsigned long)*keepAlives);
        }
    }
}

/* ================================================ MODULE API ============================================= */
/******************************************
* title: TesterTask
* brief: Tester against a car (or an EcuTask board) on USART1: connects,
*        reads the coolant temperature every TESTER_READ_PERIOD_MS and,
*        in between, reports every keep-alive the TIM3 tick sends. A lost
*        session is reported and the tester connects again.
*        Output on the USB CDC console (build with LOGGING=ON).
******************************************/
void TesterTask(void *param)
{
    uint32_t keepAlives = 0U;

    (void)param;

    TESTER_LOG("================== TesterTask ==================\n");

    for (;;)
    {
        Tester_Connect();

        while (testerCtx.connectionStatus)
        {
            (void)Tester_ReadCoolant();
            if (testerCtx.connectionStatus)
            {
                Tester_WatchKeepAlive(TESTER_READ_PERIOD_MS, &keepAlives);
            }
        }

        TESTER_LOG("[%7lu ms] session lost (ECU did not answer), connecting again\n",
                   (unsigned long)TMR_GetTimeMs(&tmrCtx));
    }
}

void EcuTask(void *param)
{
    obd_status_t status;

    (void)param;
    (void)status;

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
