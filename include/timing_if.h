#ifndef TIMING_IF_H
#define TIMING_IF_H

/*************************************************************************************************************
 * This header file provides the timing interface required for protocol timing requirements.
 * The integrator must provide implementations for their specific platform:
 *   - Bare metal: Hardware timers, busy-wait loops
 *   - RTOS: vTaskDelay, xTaskGetTickCount, software timers
 *   - POSIX: usleep, clock_gettime, timer_create
 *************************************************************************************************************/

/* ================================================ INCLUDES =============================================== */
#include "statusRetCodes.h"
#include "libobd2_config.h" /* LIBOBD2_SPT_KEEP_ALIVE_SERVICE */
#include <stdint.h>
#include <stdbool.h>

/* ================================================= MACROS ================================================ */
/* ======================================= TYPEDEFS, ENUMS, STRUCTS ======================================== */

/**
 * @brief Result of timer_init, start_timeout and stop_timeout
 */
typedef enum
{
    OBD_TMR_OK = 0U,           /* the operation was done */
    OBD_TMR_ERR_INVALID_ARG,   /* NULL or unusable handle */
    OBD_TMR_ERR_HW,            /* the timer hardware or OS timer service failed */
} obd_tmr_status_t;

/**
 * @brief Callback function type for timer expiration
 * @param pUserData User-provided context data
 */
typedef void (*timing_callback_t)(void *pUserData);

/**
 * @brief Timing operations interface
 *
 * The integrator must provide implementations for these functions.
 * All time values are in milliseconds unless otherwise specified.
 */
typedef struct
{
    /**
     * @brief Prepare the timer for use (start the time base, clear any timeout)
     * @param pHandle Platform-specific handle (e.g., timer peripheral)
     * @return OBD_TMR_OK on success, or the reason it failed
     */
    obd_tmr_status_t (*timer_init)(void *pHandle);

    /**
     * @brief Get current timestamp in milliseconds
     * @param pHandle Platform-specific handle (e.g., timer peripheral)
     * @return Current time in milliseconds (can wrap around)
     */
    uint32_t (*get_time_ms)(void *pHandle);

    /**
     * @brief Blocking delay
     * @param pHandle Platform-specific handle
     * @param delay_ms Delay duration in milliseconds
     *
     * Implementation examples:
     *   - Bare metal: busy-wait or hardware timer
     *   - FreeRTOS: vTaskDelay(pdMS_TO_TICKS(delay_ms))
     *   - POSIX: usleep(delay_ms * 1000)
     */
    void (*delay_ms)(void *pHandle, uint32_t delay_ms);

    /**
     * @brief Start a one-shot timeout timer, replacing any running one
     * @param pHandle Platform-specific handle
     * @param timeout_ms Timeout duration in milliseconds
     * @param callback Function to call on timeout (can be NULL for polling)
     * @param pUserData User data passed to callback
     * @return OBD_TMR_OK on success, or the reason it failed
     *
     * If callback is NULL, use is_timeout_expired() to poll.
     */
    obd_tmr_status_t (*start_timeout)(void *pHandle, uint32_t timeout_ms,
                                      timing_callback_t callback, void *pUserData);

    /**
     * @brief Stop/cancel the current timeout
     * @param pHandle Platform-specific handle
     * @return OBD_TMR_OK on success, or the reason it failed
     */
    obd_tmr_status_t (*stop_timeout)(void *pHandle);

    /**
     * @brief Check if timeout has expired (polling mode)
     * @param pHandle Platform-specific handle
     * @return true if a started timeout has run out, false otherwise
     *         (always false once stop_timeout was called)
     */
    bool (*is_timeout_expired)(void *pHandle);

#ifdef LIBOBD2_SPT_KEEP_ALIVE_SERVICE
    /* Keep-alive (LIBOBD2_SPT_KEEP_ALIVE_SERVICE). Both are optional: leave them NULL and call
     * LibOBD2_KeepAliveTick yourself (main loop, your own timer ISR, one task) every LIBOBD2_KEEP_ALIVE_TICK_MS. */

    /**
     * @brief Call callback(pUserData) every period_ms until stop_periodic. Independent of start_timeout.
     *
     * The callback runs one K-line exchange (up to LIBOBD2_KEEP_ALIVE_EXCHANGE_MS, P2 max with a silent ECU)
     * and may busy-wait on the UART and get_time_ms:
     *   - call it where the UART and the time base keep working (e.g. lowest interrupt priority, a task)
     *   - never call it again while it is still running (e.g. stop the timer on entry, restart it on exit)
     */
    obd_tmr_status_t (*start_periodic)(void *pHandle, uint32_t period_ms,
                                       timing_callback_t callback, void *pUserData);

    /** @brief Stop the periodic callback; returns only once the callback is not running anymore */
    obd_tmr_status_t (*stop_periodic)(void *pHandle);
#endif /* LIBOBD2_SPT_KEEP_ALIVE_SERVICE */

} obd_timing_ops_t;

typedef struct
{
    /* Timing layer */
    obd_timing_ops_t *pTimingOps;
    void *pTimingHandle;
    uint32_t timeSample; /* start of the running P2 window, set by DL_StartTimeout */
} obd_tmr_if_t;

/* ============================================ INLINE FUNCTIONS =========================================== */

/**
 * @brief Helper to calculate elapsed time handling wrap-around
 * @param start Start timestamp
 * @param now Current timestamp
 * @return Elapsed time in milliseconds
 */
static inline uint32_t timing_elapsed_ms(uint32_t start, uint32_t now)
{
    return (now >= start) ? (now - start) : (UINT32_MAX - start + now + 1);
}

/* ======================================= EXTERN GLOBAL VARIABLES ========================================= */

#endif /* TIMING_IF_H */
