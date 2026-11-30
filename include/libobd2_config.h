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

/**
 * @brief keep-alive service: keeps the ECU session open while the application sends no request
 *        (LibOBD2_KeepAliveTick, run by the port's start_periodic or by you). Needs no OS.
 *        Define LIBOBD2_NO_KEEP_ALIVE_SERVICE (here or with -D) to leave it out, e.g. when the
 *        application sends requests often enough itself.
 */
#ifndef LIBOBD2_NO_KEEP_ALIVE_SERVICE
#define LIBOBD2_SPT_KEEP_ALIVE_SERVICE
#endif /* LIBOBD2_NO_KEEP_ALIVE_SERVICE */
/* ------------------------------- Feature flags ------------------------------- */

/* ------------------------------- Configs ------------------------------- */
/*
 * Memory barrier of the keep-alive handshake (store own flag, then read the other's).
 * The compiler barrier is enough when the keep-alive and the requests run on one core (ISR or preemption).
 * Define LIBOBD2_MULTICORE when they can run on two cores at once (hosts, dual-core ESP32 / RP2040 with the
 * tick on the other core), or define LIBOBD2_BARRIER() yourself (e.g. __DMB(), memw).
 */
#ifndef LIBOBD2_BARRIER
#if defined(LIBOBD2_MULTICORE)
#define LIBOBD2_BARRIER()   __atomic_thread_fence(__ATOMIC_SEQ_CST)
#else
#define LIBOBD2_BARRIER()   __asm__ volatile("" ::: "memory")
#endif
#endif /* LIBOBD2_BARRIER */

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

