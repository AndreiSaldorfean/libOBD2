/* ================================================ INCLUDES =============================================== */
#include "iso9141_priv.h"

/* ================================================= MACROS ================================================ */
/* ============================================ LOCAL VARIABLES ============================================ */
/* ============================================ GLOBAL VARIABLES =========================================== */
/* ======================================= LOCAL FUNCTION DECLARATIONS ===================================== */
OBD2_STATIC obd_status_t ISO9141_StoreKwbAndSelectProtocol(dataLink_if_t *self, uint8_t *protocol, uint8_t kb1, uint8_t kb2);
OBD2_STATIC obd_status_t ISO9141_5BaudInit(dataLink_if_t *self, uint8_t* protocol);

OBD2_STATIC obd_status_t ISO9141_Connect_Validate(dataLink_if_t *self, uint8_t *protocol);
OBD2_STATIC obd_status_t ISO9141_Connect_Execute(dataLink_if_t *self, uint8_t *protocol);
OBD2_STATIC obd_status_t ISO9141_Connect_Verify(dataLink_if_t *self);

/* ======================================== LOCAL FUNCTION DEFINITIONS ===================================== */
/******************************************
* title: ISO9141_StoreKwbAndSelectProtocol
* brief: Stores the keyword bytes in the context and picks the header and
*        protocol that go with them.
******************************************/
OBD2_STATIC obd_status_t ISO9141_StoreKwbAndSelectProtocol(dataLink_if_t *self, uint8_t *protocol, uint8_t kb1, uint8_t kb2)
{
    iso9141_ctx_t *ctx = (iso9141_ctx_t *)(self->pDlHandle);
    obd_status_t status = {0};

    // Store keyword bytes for protocol identification
    ctx->kb1 = kb1;
    ctx->kb2 = kb2;

    // ISO9141-2
    // If 0x08 then 0x68 0x6A 0xF1 header is used always with 7 bytes of data max
    if ((ISO9141_KB_ISO9141 == kb1) && (ISO9141_KB_ISO9141 == kb2))
    {
        ctx->header = DL_ISO9141_HEADR;
        *protocol   = ISO9141;
    }
    // Can use KWP2000
    else if ((ISO9141_KB_KWP2000 == kb1) && (ISO9141_KB_KWP2000 == kb2))
    {
        // Functional addr
        // Can use kwp2000 header and len
        ctx->header = DL_KWP2000_HEADR;
        *protocol   = ISO9141; /* TODO: Change to KWP2000 once support is added for it */
    }
    // Invalid keybytes
    else
    {
        status.response = OBD_ERR_5BAUD_WRONG_KEYBYTES;
        goto exit;
    }

    ctx->protocol = *protocol;
exit:
    return status;
}

/******************************************
* title: ISO9141_5BaudInit
* brief: Runs the 5-baud wake-up (address, sync, keyword bytes, ~KB2, inverted
*        address) and selects the protocol from the keyword bytes.
******************************************/
OBD2_STATIC obd_status_t ISO9141_5BaudInit(dataLink_if_t *self, uint8_t *protocol)
{
    obd_status_t status = {0};
    uint8_t syncByte = 0;
    uint8_t kb1 = 0;
    uint8_t kb2 = 0;
    uint8_t invAddr = 0;
    uint32_t kb2SentMs = 0;
    uint32_t flushMs = 0;

    OBD2_DEBUG_ASSERT((NULL != self) && (NULL != protocol));

    LIBOBD2_TMR_Delay(self, ISO9141_W5_TIME_MIN);

    // Send address byte at 5 baud rate
    DL_SendByteBitBanged(self, ISO9141_INIT_TARGET_ADDR, ISO9141_INIT_BAUD_RATE);

    // Read Sync byte
    status = DL_ReadByteInTimeframe(self, NULL, &syncByte, ISO9141_RX_MIN(ISO9141_W1_TIME_MIN), ISO9141_W1_TIME_MAX);
    OBD2_ASSERT_BYTE_RECVD(status, OBD_ERR_5BAUD_SYNC_NOT_RECVD);
    status.response = OBD_ERR_5BAUD_WRONG_SYNC_BYTE;
    OBD2_ASSERT_EQUAL_OR_EXIT(ISO9141_SYNC_BYTE, syncByte);

    // Receive KB1 (W2 timing: 5-20ms)
    status = DL_ReadByteInTimeframe(self, NULL, &kb1, ISO9141_RX_MIN(ISO9141_W2_TIME_MIN), ISO9141_W2_TIME_MAX);
    OBD2_ASSERT_BYTE_RECVD(status, OBD_ERR_5BAUD_KB1_NOT_RECVD);

    // Receive KB2 (W3 timing: 0-20ms)
    status = DL_ReadByteInTimeframe(self, NULL, &kb2, ISO9141_W3_TIME_MIN, ISO9141_W3_TIME_MAX);
    OBD2_ASSERT_BYTE_RECVD(status, OBD_ERR_5BAUD_KB2_NOT_RECVD);

    YIELD;
    // Wait W4 (25-50ms) then send inverted KB2
    LIBOBD2_TMR_Delay(self, ISO9141_W4_TIME_MIN);
    LIBOBD2_UART_SendByte(self, ~kb2);
    kb2SentMs = LIBOBD2_TMR_GetTimeMs(self);

    // Clear echo
    LIBOBD2_UART_FlushRx(self);

    // Receive inverted address from ECU (W4 timing: 25-50ms after ~KB2). W4 runs from ~KB2, not from the
    // end of the flush: a port's flush may wait for the echo (host_serial: a few ms), which would otherwise
    // make an ECU answering early in W4 look too early.
    flushMs = timing_elapsed_ms(kb2SentMs, LIBOBD2_TMR_GetTimeMs(self));
    status.response = OBD_ERR_5BAUD_INV_ADDR_NOT_RECVD;
    status.timeout  = OBD_ERR_TIMEOUT_MAX;
    OBD2_IF_COND_GOTO_EXIT(flushMs >= ISO9141_W4_TIME_MAX);
    status = (obd_status_t){0};
    status = DL_ReadByteInTimeframe(self, NULL, &invAddr,
                                    (uint16_t)((flushMs < ISO9141_RX_MIN(ISO9141_W4_TIME_MIN)) ? (ISO9141_RX_MIN(ISO9141_W4_TIME_MIN) - flushMs) : 0U),
                                    (uint16_t)(ISO9141_W4_TIME_MAX - flushMs));
    OBD2_ASSERT_BYTE_RECVD(status, OBD_ERR_5BAUD_INV_ADDR_NOT_RECVD);
    status.response = OBD_ERR_5BAUD_WRONG_INV_ADDR;
    OBD2_ASSERT_EQUAL_OR_EXIT((uint8_t)(~ISO9141_INIT_TARGET_ADDR), invAddr);

    status = ISO9141_StoreKwbAndSelectProtocol(self, protocol, kb1, kb2);
    OBD2_ASSERT_OK(status);

    memset(&status, 0, sizeof(obd_status_t));
exit:
    return status;
}

/******************************************
* title: ISO9141_Connect_Validate
* brief: Checks the arguments of ISO9141_Connect. The link itself is
*        checked by DL_Connect.
******************************************/
OBD2_STATIC obd_status_t ISO9141_Connect_Validate(dataLink_if_t *self, uint8_t *protocol)
{
    obd_status_t status = {0};

    OBD2_DEBUG_ASSERT((NULL != self) && (NULL != self->pDlHandle));

    if (NULL == protocol)
    {
        status.response = OBD_ERR_NULL_PTR;
    }

    return status;
}

/******************************************
* title: ISO9141_Connect_Execute
* brief: Clears the protocol context and runs the 5-baud init.
******************************************/
OBD2_STATIC obd_status_t ISO9141_Connect_Execute(dataLink_if_t *self, uint8_t *protocol)
{
    iso9141_ctx_t *ctx = (iso9141_ctx_t *)(self->pDlHandle);

    memset(ctx, 0, sizeof(iso9141_ctx_t));
    return ISO9141_5BaudInit(self, protocol);
}

/******************************************
* title: ISO9141_Connect_Verify
* brief: Checks that the connection left a header in the context. Execute
*        clears the context first, so a header means init filled it in.
******************************************/
OBD2_STATIC obd_status_t ISO9141_Connect_Verify(dataLink_if_t *self)
{
    const iso9141_ctx_t *ctx = (const iso9141_ctx_t *)(self->pDlHandle);
    obd_status_t status = {0};

    if (0U == ctx->header.fmt)
    {
        status.response = OBD_ERR_PROTOCOL_NOT_FOUND;
    }

    return status;
}

/* ================================================ MODULE API ============================================= */
/******************************************
* title: ISO9141_Connect
* brief: Opens an ISO9141-2 connection to the ECU (5-baud init) and stores
*        the header to use in the protocol context.
******************************************/
obd_status_t ISO9141_Connect(dataLink_if_t *self, uint8_t* protocol)
{
    obd_status_t status = {0};

    status = ISO9141_Connect_Validate(self, protocol);
    OBD2_ASSERT_OK(status);
    status = ISO9141_Connect_Execute(self, protocol);
    OBD2_ASSERT_OK(status);
    status = ISO9141_Connect_Verify(self);

exit:
    return status;
}
