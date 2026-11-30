#ifndef UT_APP_FIXTURE_H
#define UT_APP_FIXTURE_H

/*************************************************************************************************************
 * Line shared by the app (LibOBD2_*) unit tests, the same on every platform.
 *
 * The tester talks through utAppFx.ctx. The timer ops are the platform's, except start_periodic /
 * stop_periodic: the fixture only records them, so no port thread or ISR runs the keep-alive tick behind
 * the test's back; the tests call LibOBD2_KeepAliveTick themselves.
 *
 * What sits behind the line is the platform half (specific/<platform>/ut_app_fixture_specific.*):
 *   - host_virtual: a virtual K-line; the ECU answers are queued on it by the UTAPPFX_Ecu* functions
 *   - host_serial:  the USB K-line adapter; answers a car cannot give on demand ignore the test
 *************************************************************************************************************/

/* ================================================ INCLUDES =============================================== */
#include "datalink.h"
#include "iso9141.h"
#include "libobd2.h"
#include "ut_app_fixture_specific.h"
#include <stdint.h>

/* ================================================= MACROS ================================================ */
/* ======================================= TYPEDEFS, ENUMS, STRUCTS ======================================== */
typedef struct
{
    utAppFxLine_t    line;     /* driver contexts of the platform (ut_app_fixture_specific.h) */
    iso9141_ctx_t    proto;
    obd_uart_if_t    uartIf;
    obd_timing_ops_t tmrOps;   /* the platform's timer ops with the periodic ops recorded */
    obd_tmr_if_t     tmrIf;
    dataLink_if_t    link;
    obd_ctx_t        ctx;

    /* what the library asked of start_periodic / stop_periodic */
    uint32_t          startPeriodicCnt;
    uint32_t          stopPeriodicCnt;
    uint32_t          periodMs;
    timing_callback_t periodicCb;
    void             *periodicUserData;
} utAppFixture_t;

/* ============================================ INLINE FUNCTIONS =========================================== */
/* ======================================= EXTERN GLOBAL VARIABLES ========================================= */
extern utAppFixture_t utAppFx;

/* =============================================== MODULE API ============================================== */
/* ---------------------------------------------- common half --------------------------------------------- */

/* Tester connected over ISO9141 (68 6A F1), as if LibOBD2_Init had run; the line has just become idle */
void UTAPPFX_SetUpConnected(void);

/* The platform's line with nothing connected yet, for LibOBD2_Init */
void UTAPPFX_SetUpConnection(void);

/* Current time of the line's clock, in ms */
uint32_t UTAPPFX_NowMs(void);

/* The line stays idle for ms */
void UTAPPFX_Idle(uint32_t ms);

/* The ECU answers the next 01 00 (41 00 BE 1F A8 13) */
void UTAPPFX_EcuAnswersKeepAlive(void);

/* ---------------------------------------------- platform half ------------------------------------------- */

/* Binds the platform's drivers: fills utAppFx.line, utAppFx.uartIf and utAppFx.tmrIf (platform ops) */
void UTAPPFX_SetUpLinePlatformSpecific(void);

/* The ECU answers the next request (requestLen bytes: sid + params) with answer (answerLen bytes).
 * host_serial: ignored, there is no session the car answers in (the port conformance suite runs the
 * keep-alive against the car). */
void UTAPPFX_EcuAnswers(size_t requestLen, const obd_data_t *answer, size_t answerLen);

/* The ECU answers nothing. host_serial: ignored, a car cannot be made silent on demand. */
void UTAPPFX_EcuIsSilent(void);

/* The ECU answers LibOBD2_Init (5-baud init 55 08 08 / CC, then 41 00 to 01 00). host_serial: ignored,
 * the car's session belongs to the port conformance suite. */
void UTAPPFX_EcuAnswersInit(void);

#endif /* UT_APP_FIXTURE_H */
