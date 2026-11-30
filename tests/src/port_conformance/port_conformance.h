#ifndef PORT_CONFORMANCE_H
#define PORT_CONFORMANCE_H

/* ================================================ INCLUDES =============================================== */
/* ================================================= MACROS ================================================ */
/* ======================================= TYPEDEFS, ENUMS, STRUCTS ======================================== */
/* ============================================ INLINE FUNCTIONS =========================================== */
/* ======================================= EXTERN GLOBAL VARIABLES ========================================= */
/* =============================================== MODULE API ============================================== */
/* Runs the port conformance suite, the same list on every platform. Returns the number of failed tests (0 = all passed). */
int PORT_RunTests(void);

#endif /* PORT_CONFORMANCE_H */
