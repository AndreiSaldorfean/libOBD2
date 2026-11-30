#ifndef DL_FIXTURE_H
#define DL_FIXTURE_H

/*************************************************************************************************************
 * K-line shared by the datalink tests (positive/ and negative/), the same on every platform.
 *
 * The tester is one data link (dlFx.link) on the platform's drivers. What sits behind the line is the
 * platform half (specific/<platform>/dl_fixture_specific.*):
 *   - host_virtual: a virtual K-line; the ECU bytes are queued on the line ahead of time, with the virtual
 *     time they arrive at, by the Pre*SetUpPlatformSpecific functions
 *   - host_serial:  the USB K-line adapter and a real ECU, which answers by itself
 *
 * The platform half provides dlFxLine_t, DLFX_TIME_TOLERANCE_MS and the functions marked "platform half".
 *************************************************************************************************************/

/* ================================================ INCLUDES =============================================== */
#include "datalink.h"
#include "iso9141.h"
#include "dl_fixture_specific.h"
#include <stddef.h>
#include <stdint.h>

/* ================================================= MACROS ================================================ */
/* ======================================= TYPEDEFS, ENUMS, STRUCTS ======================================== */
typedef struct
{
    dlFxLine_t    line;   /* driver contexts of the platform (dl_fixture_specific.h) */
    iso9141_ctx_t proto;
    obd_uart_if_t uartIf;
    obd_tmr_if_t  tmrIf;
    dataLink_if_t link;
} dlFixture_t;

/* ============================================ INLINE FUNCTIONS =========================================== */
/* ======================================= EXTERN GLOBAL VARIABLES ========================================= */
extern dlFixture_t dlFx;

/* =============================================== MODULE API ============================================== */
/* ---------------------------------------------- common half --------------------------------------------- */

/* The platform's line with nothing connected: protocol context cleared, no protocol bound to the link */
void DLFX_SetUpLine(void);

/* The platform's line with the tester connected over ISO9141 (DLFX_ConnectPlatformSpecific) */
void DLFX_SetUpConnectedLine(void);

/* Time of the link's clock */
uint32_t DLFX_NowMs(void);

/* ---------------------------------------------- platform half ------------------------------------------- */

/* Binds the platform's drivers: fills dlFx.line and points dlFx.uartIf / dlFx.tmrIf at them */
void DLFX_SetUpLinePlatformSpecific(void);

/* Leaves dlFx connected over ISO9141. host_virtual: made up (68 6A F1, KB 08 08). host_serial: the
 * session DL_Connect opened with the car, opened again when there is none. */
void DLFX_ConnectPlatformSpecific(void);

/* Everything the ECU needs before the tester's DL_Connect. host_virtual: queues the ECU side of the
 * 5-baud init (55 08 08, then CC). host_serial: waits P3 max, so the car has dropped any session. */
void DLFX_PreConnectSetUpPlatformSpecific(void);

/* Everything the ECU needs before the tester sends 'request' ('dataLen' bytes). host_virtual: queues the
 * ECU answer (only 01 00 is known: 41 00 BE 1F A8 13). host_serial: the car answers. */
void DLFX_PreRequestSetUpPlatformSpecific(const obd_data_t *request, size_t dataLen);

#endif /* DL_FIXTURE_H */
