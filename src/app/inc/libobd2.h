#ifndef LIBOBD2_H
#define LIBOBD2_H

/* ================================================ INCLUDES =============================================== */
#include "datalink.h"
#include "statusRetCodes.h"
#include <stdbool.h>
#include <stddef.h>
#include "libobd2_services.h"
#include "libobd2_formulas.h" /* output types and LibOBD2_DtcToString for the caller */

/* ================================================= MACROS ================================================ */
#if defined(SPT_FREERTOS)
#include "FreeRTOS.h"
#include "FreeRTOSConfig.h"
#include "task.h"
#define YIELD
#else
#define YIELD
#endif
#define LIBOBD2_CONTROL_DATA_LEN (5U) /* DATA_A..DATA_E of a $08 request / answer */

/* NOTE: the library sends requests to a single ECU per context. Talking to several ECUs is possible
 * with one context each; native support for several ECUs is planned. */
#define MAX_NUM_OF_ECUS     (1)
#define LIBOBD2_PID_RANGES  (8U)    /* bitmaps 0x00, 0x20, ... 0xE0 cover PIDs 0x01..0xFF */

#ifdef LIBOBD2_SPT_KEEP_ALIVE_SERVICE
/* Keep-alive (LibOBD2_KeepAliveTick). Each can be overridden by defining it before including.
 *   TICK_MS:     how often the tick runs (start_periodic period, or how often you call it yourself)
 *   IDLE_MS:     how long the line may be idle before the tick sends the protocol's keep-alive request
 *   EXCHANGE_MS: worst-case keep-alive exchange with an ECU that keeps the protocol timing
 *                (ISO 9141: P3 min + 6 bytes with P4 + P2 max 50 ms + answer bytes with P1 max 20 ms)
 * The ECU drops the session after P3 max without a request, so the worst case IDLE + TICK + EXCHANGE
 * (the line went idle just after a tick) has to stay below it. */
#ifndef LIBOBD2_KEEP_ALIVE_TICK_MS
#define LIBOBD2_KEEP_ALIVE_TICK_MS      (1000U)
#endif
#ifndef LIBOBD2_KEEP_ALIVE_IDLE_MS
#define LIBOBD2_KEEP_ALIVE_IDLE_MS      (P3_TIME_MAX / 2U)
#endif
#ifndef LIBOBD2_KEEP_ALIVE_EXCHANGE_MS
#define LIBOBD2_KEEP_ALIVE_EXCHANGE_MS  (400U)
#endif
#if ((LIBOBD2_KEEP_ALIVE_IDLE_MS + LIBOBD2_KEEP_ALIVE_TICK_MS + LIBOBD2_KEEP_ALIVE_EXCHANGE_MS) >= P3_TIME_MAX)
#error "LIBOBD2_KEEP_ALIVE_IDLE_MS + LIBOBD2_KEEP_ALIVE_TICK_MS + LIBOBD2_KEEP_ALIVE_EXCHANGE_MS must stay below P3_TIME_MAX"
#endif
#endif /* LIBOBD2_SPT_KEEP_ALIVE_SERVICE */

/* ======================================= TYPEDEFS, ENUMS, STRUCTS ======================================== */
typedef struct
{
    dataLink_if_t *pDataLink;
    bool connectionStatus;
    /* Row = slot of the sid in pidSids, column = PID range (see LibOBD2_IsPidSupportedByEcu) */
    uint32_t supportedPids[MAX_NUM_OF_ECUS][MAX_NUM_OF_SIDS_WITH_PIDS][LIBOBD2_PID_RANGES];
    /* Row = slot of the sid in pidSids: true if the ECU answered its "PIDs supported [01-20]" */
    bool supportedSids[MAX_NUM_OF_ECUS][MAX_NUM_OF_SIDS_WITH_PIDS]; /* TODO(#99): Optimize this to a single char instead of 6 bytes */
#ifdef LIBOBD2_SPT_KEEP_ALIVE_SERVICE
    /* Keep-alive handshake (libobd2_keep_alive.c). Each flag has one writer; lastRequestMs is only touched
     * while holding the line (between setting and clearing a flag), so a 32-bit value is safe on 8-bit MCUs. */
    volatile uint8_t userBusy;       /* written only by the request path */
    volatile uint8_t tickBusy;       /* written only by LibOBD2_KeepAliveTick */
    uint32_t lastRequestMs;          /* when the last request (user or keep-alive) was sent */
#endif /* LIBOBD2_SPT_KEEP_ALIVE_SERVICE */
} obd_ctx_t;

/* Unit of a $05 test value (Annex C) */
typedef enum
{
    LIBOBD2_UNIT_NONE,   /* manufacturer-defined TID: value, min and max are the raw bytes */
    LIBOBD2_UNIT_VOLT,
    LIBOBD2_UNIT_SECOND,
    LIBOBD2_UNIT_HERTZ,
    LIBOBD2_UNIT_COUNT,
} libobd2_unit_t;

/* One $05 oxygen sensor test result */
typedef struct
{
    uint8_t tid;
    uint8_t o2Sensor;     /* one bit set, the location as in PID $13 / $1D */
    bool hasLimits;       /* false for the constants (TIDs $01-$04): only value is reported */
    bool passed;          /* min <= value <= max; true when there are no limits */
    uint8_t rawValue, rawMin, rawMax;
    float value, min, max; /* scaled by Annex C, in unit */
    libobd2_unit_t unit;
} libobd2_o2_test_t;

/* One $06 test result: one test limit of one component (non-CAN: manufacturer scaling) */
typedef struct
{
    uint8_t tid;
    uint8_t componentId; /* bits 0-6 of the limit type & component byte */
    bool limitIsMin;     /* bit 7: limit is a minimum (else a maximum) */
    uint16_t value;
    uint16_t limit;
    bool passed;         /* value >= limit for a minimum, value <= limit for a maximum */
} libobd2_monitor_test_t;

/* ============================================ INLINE FUNCTIONS =========================================== */
/* ======================================= EXTERN GLOBAL VARIABLES ========================================= */
/* =============================================== MODULE API ============================================== */
obd_status_t LibOBD2_Init(obd_ctx_t *ctx);
obd_status_t LibOBD2_RequestService(
    obd_ctx_t *ctx,
    libobd2_sid_t obdSid,
    uint8_t *response,
    size_t* responseLen);

/* Sends any request (sid + params, requestLen bytes) and returns every answer that comes back until none
 * starts within P2 max, as received (sid + params, no header): any service, any PID, manufacturer
 * services, every ECU that answers. No answer at all is OK with answerCnt = 0. */
obd_status_t LibOBD2_RequestRaw(
    obd_ctx_t *ctx,
    const obd_data_t *request,
    size_t requestLen,
    libobd2_data_t *answers,
    size_t answerCap,
    size_t *answerCnt);

/* Which TIDs of $05, $06 or $08 the ECU supports, in the range starting at range ($00, $20, ... $E0):
 * bit 31 = TID range + 1 ... bit 0 = TID range + $20. o2Sensor is only sent for $05. */
obd_status_t LibOBD2_RequestSupportedTids(obd_ctx_t *ctx, uint8_t sid, uint8_t range, uint8_t o2Sensor, uint32_t *supported);

/* $05: the test result of TID tid for the O2 sensor at location o2Sensor */
obd_status_t LibOBD2_RequestO2SensorTest(obd_ctx_t *ctx, uint8_t tid, uint8_t o2Sensor, libobd2_o2_test_t *result);

/* $06: every result the ECU(s) report for TID tid (one per component and limit) */
obd_status_t LibOBD2_RequestMonitorTests(obd_ctx_t *ctx, uint8_t tid, libobd2_monitor_test_t *results, size_t resultCap, size_t *resultCnt);

/* $08: asks the vehicle to run test tid (e.g. $01, evaporative system leak test) with DATA_A..E, and
 * returns the DATA_A..E it answers with. The ECU may stay silent if conditions are not right. */
obd_status_t LibOBD2_RequestControl(obd_ctx_t *ctx, uint8_t tid, const uint8_t *dataIn, uint8_t *dataOut);

#ifdef LIBOBD2_SPT_KEEP_ALIVE_SERVICE
/* Keeps the ECU session open: sends the protocol's keep-alive request ($01 00 on ISO 9141) when the line was
 * idle for LIBOBD2_KEEP_ALIVE_IDLE_MS, returns at once while a request is running, and never waits. pCtx is
 * the obd_ctx_t.
 * LibOBD2_Init hands it to the port's start_periodic. A port without start_periodic: call it yourself every
 * LIBOBD2_KEEP_ALIVE_TICK_MS, always from the same context (main loop, your timer ISR or one task).
 * When the ECU does not answer, the context is marked not connected: requests return
 * OBD_ERR_NOT_INITIALIZED and the tick does nothing until LibOBD2_Init connects again. */
void LibOBD2_KeepAliveTick(void *pCtx);

/* Stops the port's periodic tick (start_periodic), e.g. before the context goes away. LibOBD2_Init stops
 * and restarts it by itself. */
obd_status_t LibOBD2_StopKeepAlive(obd_ctx_t *ctx);
#endif /* LIBOBD2_SPT_KEEP_ALIVE_SERVICE */

#endif /* LIBOBD2_H */
