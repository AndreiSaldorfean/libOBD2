#ifndef LIBOBD2_CONFIG_H
#define LIBOBD2_CONFIG_H

/* ================================================ INCLUDES =============================================== */
/* ================================================= MACROS ================================================ */

/* ------------------------------- Feature flags ------------------------------- */
/**
 * @brief protocols of the datalink layer: define LIBOBD2_SPT_<PROTOCOL> before including (or with -D) to pick
 *        them. With none defined, ISO 9141-2 is built. LIBOBD2_SPT_KWP2000: not supported yet.
 */
#if !defined(LIBOBD2_SPT_ISO9141) && !defined(LIBOBD2_SPT_KWP2000)
#define LIBOBD2_SPT_ISO9141
#endif

#if 0 /* not implemented yet */
/** @brief support for DS2 protocol in datalink layer */
#define LIBOBD2_SPT_DS2
#endif /* 0 */

/* ------------------------------- Feature flags ------------------------------- */

/* ------------------------------- Configs ------------------------------- */
/**
 * @brief P1..P4 limits from ISO 9141-2 (default). Define LIBOBD2_RELAXED_TIMING to stretch the maximums to 5 s
 *        for bench testing: an ECU then drops the session whenever a request goes unanswered (P2 max 5 s is not
 *        below P3 max), so the keep-alive cannot keep it open.
 */
#if !defined(LIBOBD2_RELAXED_TIMING) && !defined(LIBOBD2_STRICT_TIMING)
#define LIBOBD2_STRICT_TIMING
#endif
/* ------------------------------- Configs ------------------------------- */

/* ======================================= TYPEDEFS, ENUMS, STRUCTS ======================================== */
/* ======================================= EXTERN GLOBAL VARIABLES ========================================= */

#endif /* LIBOBD2_CONFIG_H */

