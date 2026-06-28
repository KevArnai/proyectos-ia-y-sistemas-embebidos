/* =========================================================================
 * adxl345_hw.h - Capa de acceso hardware al ADXL345 via I2C0 del HPS
 *
 * Declara la API de bajo nivel del acelerometro (la misma del diseno de
 * referencia de Intel "Using the Accelerometer in DE-SoC Boards", cuyo
 * header es ADXL345.h).
 *
 * Los punteros I2C0_ptr y SYSMGR_ptr los crea el driver con ioremap_nocache
 * y se comparten con esta capa como variables globales (extern).
 * ========================================================================= */
#ifndef ADXL345_HW_H
#define ADXL345_HW_H

#include <linux/types.h>

/* Punteros virtuales (los inicializa el driver con ioremap) */
extern volatile int *I2C0_ptr;
extern volatile int *SYSMGR_ptr;

/* --- Configuracion de bajo nivel (HPS) --- */
void Pinmux_Config(void);     /* rutea I2C0 a los pines del HPS  */
void I2C0_Init(void);         /* inicializa el controlador I2C0  */

/* --- ADXL345 ---
 * Tipos de KERNEL (u8/s16): el kernel no garantiza uint8_t/int16_t en
 * espacio de kernel. Mismos tipos que usa el modulo del Lab2 (accel.c). */
void ADXL345_Init(void);
void ADXL345_REG_READ(u8 address, u8 *value);
void ADXL345_REG_WRITE(u8 address, u8 value);
void ADXL345_REG_MULTI_READ(u8 address, u8 values[], u8 len);
void ADXL345_XYZ_Read(s16 xyz[3]);
void ADXL345_IdRead(u8 *id);
int  ADXL345_IsDataReady(void);
int  ADXL345_Scale(void);     /* factor de escala en mg/LSB */

#endif /* ADXL345_HW_H */
