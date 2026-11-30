#ifndef APP_FIXTURE_H
#define APP_FIXTURE_H

/*************************************************************************************************************
 * Line shared by the app (LibOBD2_*) tests (positive/ and negative/), the same on every platform.
 *
 * The tester talks to the ECU through appFx.ctx. What sits behind the line is the platform half
 * (specific/<platform>/app_fixture_specific.*):
 *   - host_virtual: a virtual K-line and the ECU simulator (ecu/); the ECU answers are queued on the line
 *     ahead of time by the Pre*SetUpPlatformSpecific functions
 *   - host_serial:  the USB K-line adapter and a real ECU, which answers by itself
 *
 * The platform half provides appFxLine_t and the functions marked "platform half" below.
 *************************************************************************************************************/

/* ================================================ INCLUDES =============================================== */
#include "datalink.h"
#include "iso9141.h"
#include "libobd2.h"
#include "libobd2_services.h"
#include "app_fixture_specific.h"
#include <stdint.h>

/* ================================================= MACROS ================================================ */
#define APPFX_RESPONSE_BUF_LEN 64u

/* ======================================= TYPEDEFS, ENUMS, STRUCTS ======================================== */
typedef struct
{
    appFxLine_t   line;   /* driver contexts of the platform (app_fixture_specific.h) */
    iso9141_ctx_t proto;
    obd_uart_if_t uartIf;
    obd_tmr_if_t  tmrIf;
    dataLink_if_t link;
    obd_ctx_t     ctx;
} appFixture_t;

/* ============================================ INLINE FUNCTIONS =========================================== */
/* ======================================= EXTERN GLOBAL VARIABLES ========================================= */
extern appFixture_t appFx;

/* =============================================== MODULE API ============================================== */
/* ---------------------------------------------- common half --------------------------------------------- */

/* Tester connected to the ECU, ready for requests (APPFX_ConnectPlatformSpecific) */
void APPFX_SetUpLine(void);

/* The platform's line with nothing connected yet, for LibOBD2_Init: the context of 'dlProtocol' is
 * cleared, no protocol is bound to the link, the context is not initialised and no sid is known. */
void APPFX_SetUpConnection(uint8_t dlProtocol);

/* ---------------------------------------------- platform half ------------------------------------------- */

/* Binds the platform's drivers: fills appFx.line and points appFx.uartIf / appFx.tmrIf at them */
void APPFX_SetUpLinePlatformSpecific(void);

/* Leaves appFx connected. host_virtual: there is no ECU to connect to, so the connection is made up
 * (ISO9141 68 6A F1, KB 08 08, every sid and PID supported, as if LibOBD2_Init had run).
 * host_serial: the session LibOBD2_Init opened with the car, opened again when there is none. */
void APPFX_ConnectPlatformSpecific(void);

/* Everything the ECU needs before the tester's LibOBD2_Init. host_virtual: queues the 5-baud init
 * (55 08 08, CC) and 41 00 08 00 00 00 to "PIDs supported [01-20]". host_serial: waits P3 max, so the
 * car has dropped any session. */
void APPFX_PreInitSetUpPlatformSpecific(void);

/* Everything the ECU needs before the tester runs LibOBD2_RequestService(obdSid). host_virtual: queues
 * what the ECU simulator answers to every request of the service. host_serial: the car answers. */
void APPFX_PreRequestSetUpPlatformSpecific(libobd2_sid_t obdSid);

#endif /* APP_FIXTURE_H */
