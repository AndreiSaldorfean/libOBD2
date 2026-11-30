#ifndef LIBOBD2_PRIV_H
#define LIBOBD2_PRIV_H

/* ================================================ INCLUDES =============================================== */
#include "libobd2.h"
#include "libobd2_services.h"
#include <stdbool.h>
#include <stdint.h>

/* ================================================= MACROS ================================================ */
#ifdef LIBOBD2_SPT_KEEP_ALIVE_SERVICE
/* The context's timer interface, and whether it is usable (LibOBD2_Init runs before DL_Connect checks it) */
#define LIBOBD2_TMR_VALID(ctx)      ((NULL != (ctx)->pDataLink->pTmr) && \
                                     (NULL != (ctx)->pDataLink->pTmr->pTimingOps) && \
                                     (NULL != (ctx)->pDataLink->pTmr->pTimingHandle) && \
                                     (NULL != (ctx)->pDataLink->pTmr->pTimingOps->get_time_ms) && \
                                     (NULL != (ctx)->pDataLink->pTmr->pTimingOps->delay_ms))
#define LIBOBD2_TMR_OPS(ctx)        ((ctx)->pDataLink->pTmr->pTimingOps)
#define LIBOBD2_TMR_HANDLE(ctx)     ((ctx)->pDataLink->pTmr->pTimingHandle)
#define LIBOBD2_LINK_NOW_MS(ctx)    (LIBOBD2_TMR_OPS(ctx)->get_time_ms(LIBOBD2_TMR_HANDLE(ctx)))
#endif /* LIBOBD2_SPT_KEEP_ALIVE_SERVICE */
#define LIBOBD2_POSITIVE_RESP_OFFSET  (0x40U) /* sid of a positive response = request sid + 0x40 */

/** NOTE: so far the library doesn't support to send requests
 * do differnt ECUS, only to a single one, natively. Ofc its possible
 * if the user does so, but its planned in the future for the library
 * to have this support. */
#define MAX_NUM_OF_ECUS               (1)
#define LIBOBD2_PID_RANGES            (8U)    /* bitmaps 0x00, 0x20, ... 0xE0 cover PIDs 0x01..0xFF */

/* ============================================ INLINE FUNCTIONS =========================================== */
/* ======================================= EXTERN GLOBAL VARIABLES ========================================= */
/* =============================================== MODULE API ============================================== */
obd_status_t LibOBD2_ReadSupportedPids(obd_ctx_t *ctx);
bool LibOBD2_IsLibobd2SidSupported(obd_ctx_t *ctx, libobd2_sid_t libobd2Sid);

#ifdef LIBOBD2_SPT_KEEP_ALIVE_SERVICE
obd_status_t LibOBD2_StartKeepAlive(obd_ctx_t *ctx);
void LibOBD2_LinkTakeUser(obd_ctx_t *ctx);
void LibOBD2_LinkReleaseUser(obd_ctx_t *ctx);
#endif /* LIBOBD2_SPT_KEEP_ALIVE_SERVICE */

#endif /* LIBOBD2_PRIV_H */
