/* ================================================ INCLUDES =============================================== */
#include "serial_line.h"
#include <stdlib.h>

/* ================================================= MACROS ================================================ */
/* ============================================ LOCAL VARIABLES ============================================ */
static serialUartCtx_t serialUart;

/* ============================================ GLOBAL VARIABLES =========================================== */
/* ======================================= LOCAL FUNCTION DECLARATIONS ===================================== */
/* ======================================== LOCAL FUNCTION DEFINITIONS ===================================== */
/* ================================================ MODULE API ============================================= */
bool SERIAL_LINE_Open(void)
{
    serialUart = (serialUartCtx_t){ .portName = SERIAL_LINE_PortName() };

    return UART_Init(&serialUart);
}

const char *SERIAL_LINE_PortName(void)
{
    const char *portName = getenv(SERIAL_LINE_PORT_ENV);

    return (NULL != portName) ? portName : SERIAL_LINE_PORT_DEFAULT;
}

serialUartCtx_t *SERIAL_LINE_Uart(void)
{
    return &serialUart;
}
