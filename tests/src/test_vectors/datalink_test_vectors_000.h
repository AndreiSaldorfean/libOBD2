#ifndef DATALINK_TEST_VECTORS_000_H
#define DATALINK_TEST_VECTORS_000_H

/* ================================================ INCLUDES =============================================== */
#include "datalink.h"
#include "iso9141.h"
#include "ecu_iso9141.h"
#ifndef PLATFORM_HOST_VIRTUAL
#include "driver_test_vectors_000.h"
#else
#include "driver_test_vectors_001.h"
#endif
/* ================================================= MACROS ================================================ */
#define MSG_00_SIZE        (0x6U)

/* ======================================= TYPEDEFS, ENUMS, STRUCTS ======================================== */
/* ============================================ INLINE FUNCTIONS =========================================== */
/* ======================================= EXTERN GLOBAL VARIABLES ========================================= */
/* =============================================== MODULE API ============================================== */
static const header_t header_tester =
{
    .fmt     = 0x68,
    .trgAddr = 0x6A,
    .srcAddr = 0xF1,
};

static const header_t header_ecu =
{
    .fmt     = 0x48,
    .trgAddr = 0x6B,
    .srcAddr = 0x12,
};

static const obd_data_t data_tester =
{
    .sid   = 0x01,
    .param = {0x05}
};

static const obd_data_t data_ecu =
{
    .sid   = 0x41,
    .param = {0x05, 0x9A}
};

static const message_t msg_ecu =
{
    .cs = 0XA5,
    .data = data_ecu,
    .header = header_ecu
};

static const message_t msg_tester =
{
    .cs = 0XC9,
    .data = data_tester,
    .header = header_tester
};

static iso9141_ctx_t dl_ctx_tester =
{
    .header = header_tester
};

static iso9141_ctx_t dl_ctx_ecu   =
{
    .header = header_ecu
};

/****************************** OPS & CONFIGS ******************************/
static obd_uart_if_t uart_if_ecu =
{
    .pUartOps    = &uart_ops,
    .pUartHandle = &uart_ctx_ecu,
};

static obd_tmr_if_t tmr_if_ecu =
{
    .pTimingOps    = &tmr_ops,
    .pTimingHandle = &tmr_ctx_ecu,
};

static dataLink_if_t dl_ecu =
{
    .pDlHandle        = &dl_ctx_ecu,
    .pUart            = &uart_if_ecu,
    .pTmr             = &tmr_if_ecu,
    .connect          = ECU_ISO9141_Connect,
    .send_request     = ECU_ISO9141_SendRequest,
    .recv_response    = ECU_ISO9141_RecvResponse,
};

static obd_uart_if_t uart_if_tester =
{
    .pUartOps    = &uart_ops,
    .pUartHandle = &uart_ctx_tester,
};

static obd_tmr_if_t tmr_if_tester =
{
    .pTimingOps    = &tmr_ops,
    .pTimingHandle = &tmr_ctx_tester,
};

static dataLink_if_t dl_tester =
{
    .pDlHandle        = &dl_ctx_tester,
    .pUart            = &uart_if_tester,
    .pTmr             = &tmr_if_tester,
    .connect          = ISO9141_Connect,
    .send_request     = ISO9141_SendRequest,
    .recv_response    = ISO9141_RecvResponse,
};

#endif /* DATALINK_TEST_VECTORS_000_H */


