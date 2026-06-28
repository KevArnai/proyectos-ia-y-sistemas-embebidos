/* =========================================================================
 * lcd.h - Pantalla LCD LT24 (controlador ILI9341)
 * Basado en ILI9341.c del Lab6, adaptado al mapeo unico del LW bridge.
 *
 * Para el HMI exponemos primitivas (clear, rectangulo, punto) y una funcion
 * de alto nivel lcd_mostrar_estado() que pinta el panel de monitorizacion.
 * (El render de texto con fuentes se puede anadir luego desde simple_text.c
 *  del Lab6 -> ver docs/PENDIENTE.md).
 * ========================================================================= */
#ifndef LCD_H
#define LCD_H

#include <stdint.h>

int  lcd_init(void);
void lcd_clear(uint16_t color);
void lcd_punto(uint16_t x, uint16_t y, uint16_t color);
void lcd_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void lcd_close(void);

/* HMI de alto nivel: pinta el estado del sistema.
 *   en_alerta : 0 = monitorizacion normal, 1 = alerta activa
 *   rms       : nivel de vibracion actual (mg RMS)
 *   umbral    : umbral configurado (mg RMS)
 * Dibuja una banda de estado (verde/rojo) y una barra de nivel vs umbral. */
void lcd_mostrar_estado(int en_alerta, int rms, int umbral);

#endif /* LCD_H */
