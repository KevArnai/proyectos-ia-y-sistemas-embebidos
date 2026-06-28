/* =========================================================================
 * lcd.c - LCD LT24 / ILI9341 (Lab6) sobre el LW bridge compartido
 * ========================================================================= */
#include "lcd.h"
#include "config.h"
#include "lwbridge.h"
#include "address_map_arm_DE10.h"

#include <stdio.h>

#if !MODO_SIMULACION
#include <unistd.h>

/* Punteros virtuales a los dos controladores del LT24 (offsets del LW bridge) */
static volatile int32_t *RST = NULL;   /* LCD_RESET_N_BASE      (0x4220) */
static volatile int32_t *LT  = NULL;   /* LT24_CONTROLLER_0_BASE(0x4230) */

#define WR_REG(v)   (*(LT + 0x00) = (v))
#define WR_DATA(v)  (*(LT + 0x01) = (v))
#define SET_RST     (*(RST + 0) = 0x01)
#define CLR_RST     (*(RST + 0) = 0x00)

static void delay_ms(int ms) { while (ms--) usleep(1000); }

static void lcd_set_cursor(uint16_t x, uint16_t y)
{
    WR_REG(0x2A); WR_DATA(x >> 8); WR_DATA(x & 0xFF);
    WR_REG(0x2B); WR_DATA(y >> 8); WR_DATA(y & 0xFF);
    WR_REG(0x2C);
}

/* Secuencia de inicializacion ILI9341 (identica al Lab6) */
static void lcd_init_panel(void)
{
    SET_RST; delay_ms(1);
    CLR_RST; delay_ms(10);
    SET_RST; delay_ms(120);

    WR_REG(0x11);                                   /* Sleep out */
    WR_REG(0xCF); WR_DATA(0x00); WR_DATA(0x81); WR_DATA(0xC0);
    WR_REG(0xED); WR_DATA(0x64); WR_DATA(0x03); WR_DATA(0x12); WR_DATA(0x81);
    WR_REG(0xE8); WR_DATA(0x85); WR_DATA(0x01); WR_DATA(0x798);
    WR_REG(0xCB); WR_DATA(0x39); WR_DATA(0x2C); WR_DATA(0x00); WR_DATA(0x34); WR_DATA(0x02);
    WR_REG(0xF7); WR_DATA(0x20);
    WR_REG(0xEA); WR_DATA(0x00); WR_DATA(0x00);
    WR_REG(0xB1); WR_DATA(0x00); WR_DATA(0x1B);
    WR_REG(0xB6); WR_DATA(0x0A); WR_DATA(0xA2);
    WR_REG(0xC0); WR_DATA(0x05);
    WR_REG(0xC1); WR_DATA(0x11);
    WR_REG(0xC5); WR_DATA(0x45); WR_DATA(0x45);
    WR_REG(0xC7); WR_DATA(0xA2);
    WR_REG(0x36); WR_DATA(0x08);
    WR_REG(0xF2); WR_DATA(0x00);
    WR_REG(0x26); WR_DATA(0x01);
    WR_REG(0x3A); WR_DATA(0x55);                    /* 16 bits/pixel */
    WR_REG(0x29);                                   /* Display ON */
    WR_REG(0x2C);
}
#endif /* !MODO_SIMULACION */

int lcd_init(void)
{
#if MODO_SIMULACION
    printf("[lcd] SIMULACION: el HMI se vuelca por consola.\n");
    return 0;
#else
    RST = (volatile int32_t *)lwbridge_ptr(LCD_RESET_N_BASE);
    LT  = (volatile int32_t *)lwbridge_ptr(LT24_CONTROLLER_0_BASE);
    if (!RST || !LT) {
        fprintf(stderr, "[lcd] ERROR: lwbridge no inicializado.\n");
        return -1;
    }
    lcd_init_panel();
    lcd_clear(COLOR_NEGRO);
    return 0;
#endif
}

void lcd_clear(uint16_t color)
{
#if MODO_SIMULACION
    (void)color;
#else
    long n;
    lcd_set_cursor(0, 0);
    WR_REG(0x2C);
    for (n = 0; n < (long)LCD_ANCHO * LCD_ALTO; n++)
        WR_DATA(color);
#endif
}

void lcd_punto(uint16_t x, uint16_t y, uint16_t color)
{
#if MODO_SIMULACION
    (void)x; (void)y; (void)color;
#else
    lcd_set_cursor(x, y);
    WR_REG(0x2C);
    WR_DATA(color);
#endif
}

void lcd_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
#if MODO_SIMULACION
    (void)x; (void)y; (void)w; (void)h; (void)color;
#else
    uint16_t i, j;
    for (j = 0; j < h; j++) {
        lcd_set_cursor(x, y + j);
        WR_REG(0x2C);
        for (i = 0; i < w; i++)
            WR_DATA(color);
    }
#endif
}

void lcd_mostrar_estado(int en_alerta, int rms, int umbral)
{
#if MODO_SIMULACION
    printf("[LCD] %s | vibracion=%4d mg | umbral=%4d mg\n",
           en_alerta ? "*** ALERTA ***" : "  NORMAL      ", rms, umbral);
#else
    /* Banda superior de estado (verde = normal, rojo = alerta) */
    lcd_rect(0, 0, LCD_ANCHO, 60, en_alerta ? COLOR_ROJO : COLOR_VERDE);

    /* Barra de nivel de vibracion (0..umbral*2 escalado al ancho) */
    int max = umbral * 2; if (max < 1) max = 1;
    int largo = (rms * LCD_ANCHO) / max;
    if (largo > LCD_ANCHO) largo = LCD_ANCHO;
    lcd_rect(0, 140, LCD_ANCHO, 30, COLOR_NEGRO);            /* fondo barra */
    lcd_rect(0, 140, largo, 30, en_alerta ? COLOR_ROJO : COLOR_AMARILLO);

    /* Marca del umbral (linea vertical); cuidado con el borde derecho:
     * si x+w supera 239, el ILI9341 envuelve a la fila siguiente. */
    int xu = (umbral * LCD_ANCHO) / max;
    if (xu > LCD_ANCHO - 2) xu = LCD_ANCHO - 2;
    if (xu >= 0)
        lcd_rect(xu, 135, 2, 40, COLOR_BLANCO);
#endif
}

void lcd_close(void)
{
#if !MODO_SIMULACION
    RST = NULL; LT = NULL;
#endif
}
