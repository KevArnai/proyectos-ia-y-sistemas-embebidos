/* =========================================================================
 * uart.h - UART FPGA (Intel "Serial Port") para registro de eventos
 * Basado en hello_uart_linux.c del Lab4, sobre el LW bridge compartido.
 * ========================================================================= */
#ifndef UART_H
#define UART_H

int  uart_init(void);          /* configura la UART a 115200 8N1 */
void uart_puts(const char *s); /* envia una cadena por la UART    */
void uart_close(void);

#endif /* UART_H */
