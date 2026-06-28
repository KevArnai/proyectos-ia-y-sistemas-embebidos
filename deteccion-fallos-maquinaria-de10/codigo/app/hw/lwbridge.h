/* =========================================================================
 * lwbridge.h - Acceso al Lightweight HPS-to-FPGA Bridge
 *
 * Centraliza el patron mmap("/dev/mem") + LW_BRIDGE que repiten TODOS los
 * labs (3, 4, 6, 7). En lugar de que cada dispositivo abra su propio mapeo,
 * mapeamos el bridge UNA sola vez y cada modulo (ADC, LCD, UART) calcula su
 * puntero sumando su offset (ADC_SPI_BASE, LT24_CONTROLLER_0_BASE, ...).
 *
 * NOTA: el G-Sensor NO usa este bridge: cuelga del I2C0 del HPS (0xFFC04000)
 * y se gestiona desde el modulo de kernel, no desde aqui.
 * ========================================================================= */
#ifndef LWBRIDGE_H
#define LWBRIDGE_H

#include <stdint.h>

/* Inicializa el mapeo del LW bridge. Devuelve 0 en exito, -1 en error.
 * En MODO_SIMULACION no hace nada y devuelve 0. */
int  lwbridge_init(void);

/* Libera el mapeo. */
void lwbridge_close(void);

/* Devuelve un puntero (volatile) al registro situado en 'offset' bytes
 * dentro del LW bridge. Ej: lwbridge_ptr(ADC_SPI_BASE).
 * En MODO_SIMULACION devuelve NULL (los modulos no deben desreferenciarlo). */
volatile void *lwbridge_ptr(uint32_t offset);

#endif /* LWBRIDGE_H */
