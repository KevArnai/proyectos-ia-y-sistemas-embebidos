/* =========================================================================
 * adc.h - Lectura del ADC LTC2308 (joystick analogico)
 * Basado en la solucion del Lab3 (adc_spi_linux.c), refactorizado para
 * usar el mapeo unico del LW bridge (lwbridge.c).
 * ========================================================================= */
#ifndef ADC_H
#define ADC_H

/* Inicializa el controlador SPI del ADC. Devuelve 0/-1. */
int adc_init(void);

/* Lee un canal (0..7) del LTC2308 y devuelve el codigo de 12 bits (0..4095).
 * Internamente hace la doble lectura (pipeline del ADC). */
int adc_leer_canal(int canal);

void adc_close(void);

#endif /* ADC_H */
