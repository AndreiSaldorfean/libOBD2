/* ================================================ INCLUDES =============================================== */
#include "libobd2.h"
#include "libobd2_priv.h"
#include "datalink.h"
#include "statusRetCodes.h"
#include "utils.h"
#include <stddef.h>

/*
 * Keep-alive: keeps the ECU session open while the application sends no request (the ECU drops it after
 * P3 max).
 *
 * Who runs the tick: the port, through the optional start_periodic op (its own ISR, thread or task), or the
 * integrator, from one context. The library needs no OS, no atomics and no lock from the port.
 *
 * Who owns the line: a two-flag handshake, each flag with a single writer. Each side sets its own flag and
 * then reads the other's (LIBOBD2_BARRIER keeps that order), so both cannot see the other's flag clear:
 *   - the tick never waits: while a request runs it skips (the request resets P3 anyway)
 *   - a request waits (delay_ms) only while a tick is mid-exchange; with the tick in an ISR this never
 *     happens, because the ISR always finishes before the code it interrupted runs again
 * It needs only single-byte loads / stores, which every MCU has (AVR, Cortex-M0, ESP8266, RV32 without A).
 */
#ifdef LIBOBD2_SPT_KEEP_ALIVE_SERVICE

/* ================================================= MACROS ================================================ */
#define LIBOBD2_LINK_WAIT_MS  (1U)  /* poll period of a request waiting for a running tick */

/* ============================================ LOCAL VARIABLES ============================================ */
/* ============================================ GLOBAL VARIABLES =========================================== */
/* ======================================= LOCAL FUNCTION DECLARATIONS ===================================== */
OBD2_STATIC bool LibOBD2_KeepAliveIsDue(const obd_ctx_t *ctx);

/* ======================================== LOCAL FUNCTION DEFINITIONS ===================================== */
/******************************************
* title: LibOBD2_KeepAliveIsDue
* brief: True when the context is connected and the line was idle for
*        LIBOBD2_KEEP_ALIVE_IDLE_MS. Only called while the tick owns the line.
******************************************/
OBD2_STATIC bool LibOBD2_KeepAliveIsDue(const obd_ctx_t *ctx)
{
    return ctx->connectionStatus &&
           (timing_elapsed_ms(ctx->lastRequestMs, LIBOBD2_LINK_NOW_MS(ctx)) >= LIBOBD2_KEEP_ALIVE_IDLE_MS);
}

/* ================================================ MODULE API ============================================= */
/******************************************
* title: LibOBD2_LinkTakeUser
* brief: Request side of the handshake: claims the line, waits until a
*        running keep-alive exchange is done.
******************************************/
void LibOBD2_LinkTakeUser(obd_ctx_t *ctx)
{
    OBD2_DEBUG_ASSERT((NULL != ctx) && (NULL != ctx->pDataLink));

    ctx->userBusy = 1U;
    LIBOBD2_BARRIER();

    /* A tick can only run once the timer works; without one the request fails in the data link anyway */
    if (LIBOBD2_TMR_VALID(ctx))
    {
        while (0U != ctx->tickBusy)
        {
            LIBOBD2_TMR_OPS(ctx)->delay_ms(LIBOBD2_TMR_HANDLE(ctx), LIBOBD2_LINK_WAIT_MS);
            LIBOBD2_BARRIER();
        }
    }
}

/******************************************
* title: LibOBD2_LinkReleaseUser
* brief: Restarts the idle time and gives the line back.
******************************************/
void LibOBD2_LinkReleaseUser(obd_ctx_t *ctx)
{
    OBD2_DEBUG_ASSERT((NULL != ctx) && (NULL != ctx->pDataLink));

    if (LIBOBD2_TMR_VALID(ctx))
    {
        ctx->lastRequestMs = LIBOBD2_LINK_NOW_MS(ctx);
    }
    LIBOBD2_BARRIER();
    ctx->userBusy = 0U;
}

/******************************************
* title: LibOBD2_StartKeepAlive
* brief: Restarts the idle time and asks the port to run
*        LibOBD2_KeepAliveTick periodically, if it has start_periodic.
*        Called by LibOBD2_Init once connected.
******************************************/
obd_status_t LibOBD2_StartKeepAlive(obd_ctx_t *ctx)
{
    obd_status_t status = {0};

    OBD2_DEBUG_ASSERT((NULL != ctx) && (NULL != ctx->pDataLink) && LIBOBD2_TMR_VALID(ctx));

    ctx->lastRequestMs = LIBOBD2_LINK_NOW_MS(ctx);

    /* No start_periodic: the integrator runs LibOBD2_KeepAliveTick */
    OBD2_IF_COND_GOTO_EXIT(NULL == LIBOBD2_TMR_OPS(ctx)->start_periodic);

    status.response = OBD_ERR_CONN_TIMER_INIT_FAILED;
    OBD2_IF_COND_GOTO_EXIT(OBD_TMR_OK != LIBOBD2_TMR_OPS(ctx)->start_periodic(LIBOBD2_TMR_HANDLE(ctx),
                                                                              LIBOBD2_KEEP_ALIVE_TICK_MS,
                                                                              LibOBD2_KeepAliveTick, ctx));
    status.response = OBD_STATUS_OK;

exit:
    return status;
}

/******************************************
* title: LibOBD2_StopKeepAlive
* brief: Stops the port's periodic tick. Nothing to do without
*        stop_periodic.
******************************************/
obd_status_t LibOBD2_StopKeepAlive(obd_ctx_t *ctx)
{
    obd_status_t status = {0};

    status.response = OBD_ERR_NULL_PTR;
    OBD2_IF_COND_GOTO_EXIT((NULL == ctx) || (NULL == ctx->pDataLink));
    status.response = OBD_STATUS_OK;

    if (LIBOBD2_TMR_VALID(ctx) && (NULL != LIBOBD2_TMR_OPS(ctx)->stop_periodic))
    {
        (void)LIBOBD2_TMR_OPS(ctx)->stop_periodic(LIBOBD2_TMR_HANDLE(ctx));
    }

exit:
    return status;
}

/******************************************
* title: LibOBD2_KeepAliveTick
* brief: Sends the protocol's keep-alive request when the line was idle for
*        LIBOBD2_KEEP_ALIVE_IDLE_MS. Returns at once while a request is
*        running; never waits. No answer: the context is not connected
*        anymore, until LibOBD2_Init connects again.
******************************************/
void LibOBD2_KeepAliveTick(void *pCtx)
{
    obd_ctx_t *ctx = (obd_ctx_t *)pCtx;
    obd_status_t status = {0};

    OBD2_DEBUG_ASSERT((NULL != ctx) && (NULL != ctx->pDataLink) && LIBOBD2_TMR_VALID(ctx));

    ctx->tickBusy = 1U;
    LIBOBD2_BARRIER();

    if ((0U == ctx->userBusy) && LibOBD2_KeepAliveIsDue(ctx))
    {
        status = DL_KeepAlive(ctx->pDataLink);
        ctx->lastRequestMs = LIBOBD2_LINK_NOW_MS(ctx);

        if (OBD_STATUS_OK != status.response)
        {
            ctx->connectionStatus = false;
        }
    }

    LIBOBD2_BARRIER();
    ctx->tickBusy = 0U;
}

#endif /* LIBOBD2_SPT_KEEP_ALIVE_SERVICE */
