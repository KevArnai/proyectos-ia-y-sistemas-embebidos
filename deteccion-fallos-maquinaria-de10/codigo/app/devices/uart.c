/* =========================================================================
 * uart.c - UART FPGA Avalon "Serial Port" (Lab4) para logs
 * ========================================================================= */
#include "uart.h"
#include "config.h"
#include "lwbridge.h"
#include "address_map_arm_DE10.h"

#include <stdio.h>
#include <string.h>

#if !MODO_SIMULACION
#include <unistd.h>
#include "altera_avalon_uart_regs.h"

/* Divisor para 115200 bps con SysclkFreq = 100MHz (Lab4) */
#define DIVISOR_B115200  868
#define ESPERA_US        5
/* Tope de espera por caracter: ~10 ms. Evita que un cable suelto o el control
 * de flujo (CTS sin asertar) cuelguen el hilo de comunicacion para siempre. */
#define MAX_ESPERA_UART  2000

static volatile unsigned int *U = NULL;   /* registros de la UART */

static int put_char(char c)
{
    if (U[ALTERA_AVALON_UART_STATUS_REG] & ALTERA_AVALON_UART_STATUS_TRDY_MSK) {
        U[ALTERA_AVALON_UART_TXDATA_REG] = c;
        return 1;
    }
    return 0;
}
#endif /* !MODO_SIMULACION */

int uart_init(void)
{
#if MODO_SIMULACION
    printf("[uart] SIMULACION: los logs por UART se vuelcan por consola.\n");
    return 0;
#else
    U = (volatile unsigned int *)lwbridge_ptr(ALTERA_UART_BASE);
    if (!U) {
        fprintf(stderr, "[uart] ERROR: lwbridge no inicializado.\n");
        return -1;
    }
    U[ALTERA_AVALON_UART_CONTROL_REG] = ALTERA_AVALON_UART_CONTROL_RTS_MSK;
    U[ALTERA_AVALON_UART_DIVISOR_REG] = DIVISOR_B115200;
    return 0;
#endif
}

void uart_puts(const char *s)
{
#if MODO_SIMULACION
    printf("[UART-LOG] %s", s);
#else
    int i = 0, n = (int)strlen(s);
    while (i < n) {
        int intentos = 0;
        while (!put_char(s[i])) {
            if (++intentos > MAX_ESPERA_UART)
                return;   /* la UART no transmite (CTS?): abortar, no colgar */
            usleep(ESPERA_US);
        }
        i++;
    }
#endif
}

void uart_close(void)
{
#if !MODO_SIMULACION
    U = NULL;
#endif
}
