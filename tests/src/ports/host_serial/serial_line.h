#ifndef SERIAL_LINE_H
#define SERIAL_LINE_H

/*************************************************************************************************************
 * The one K-line adapter of a host_serial test run, shared by the fixtures of every layer: the serial port
 * is exclusive, so drivers, datalink and app all drive the same serialUartCtx_t.
 *
 * Port: $LIBOBD2_SERIAL_PORT, default /dev/ttyUSB0. SERIAL_LINE_Open() runs once, before the first test
 * (targetPreTestsInit); the run stops there when no adapter opens.
 *************************************************************************************************************/

/* ================================================ INCLUDES =============================================== */
#include "libobd2_uart_port.h"
#include <stdbool.h>

/* ================================================= MACROS ================================================ */
#define SERIAL_LINE_PORT_ENV     "LIBOBD2_SERIAL_PORT"
#define SERIAL_LINE_PORT_DEFAULT "/dev/ttyUSB0"

/* ======================================= TYPEDEFS, ENUMS, STRUCTS ======================================== */
/* ============================================ INLINE FUNCTIONS =========================================== */
/* ======================================= EXTERN GLOBAL VARIABLES ========================================= */
/* =============================================== MODULE API ============================================== */
/* Opens and configures the adapter. False when it cannot be opened. */
bool SERIAL_LINE_Open(void);

/* Name of the port SERIAL_LINE_Open() uses */
const char *SERIAL_LINE_PortName(void);

/* The adapter's UART context (opened by SERIAL_LINE_Open) */
serialUartCtx_t *SERIAL_LINE_Uart(void);

#endif /* SERIAL_LINE_H */
