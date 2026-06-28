/* =========================================================================
 * adxl345_hw.c - Acceso al ADXL345 por el I2C0 del HPS (DE10-Standard)
 *
 * IMPLEMENTACION REAL basada en el tutorial de Intel FPGA University
 * Program "Using the Accelerometer in DE-SoC Boards" (la misma usada y
 * documentada en la solucion del Lab2: labs/Lab 2/solucion/).
 *
 * El driver (gsensor_driver.c) mapea con ioremap:
 *   I2C0_ptr   -> 0xFFC04000 (controlador DesignWare I2C0, span 0x100)
 *   SYSMGR_ptr -> 0xFFD08000 (System Manager / pinmux,     span 0x800)
 *
 * Configuracion para DETECCION DE VIBRACION (distinta del Lab2):
 *   - Output data rate: 200 Hz  (el hilo de adquisicion muestrea a 200 Hz)
 *   - Full resolution, +/-16 g  -> escala ~3.9 mg/LSB (devolvemos 4)
 *
 * Todas las esperas estan ACOTADAS (esto corre en el kernel: no debe
 * colgarse nunca). En caso de timeout se registra el error con printk y
 * se limpia la condicion de abort del controlador.
 *
 * ADXL345_HW_STUB: poner a 1 para volver a los datos sinteticos (solo
 * util para depurar la infraestructura del char-driver sin tocar el bus).
 * ========================================================================= */
#include "adxl345_hw.h"
#include "adxl345_regs.h"       /* defines de registros (version kernel-safe) */
#include <linux/kernel.h>
#include <linux/delay.h>

/* 0 = acceso real al hardware ; 1 = datos sinteticos (debug infra) */
#define ADXL345_HW_STUB  0

/* ---------------- Offsets I2C0 (en palabras de 32 bits) ------------------ */
#define R_CON            (0x00/4)
#define R_TAR            (0x04/4)
#define R_DATA_CMD       (0x10/4)
#define R_FS_SCL_HCNT    (0x1C/4)
#define R_FS_SCL_LCNT    (0x20/4)
#define R_CLR_TX_ABRT    (0x54/4)
#define R_ENABLE         (0x6C/4)
#define R_RXFLR          (0x78/4)
#define R_TX_ABRT_SRC    (0x80/4)
#define R_ENABLE_STATUS  (0x9C/4)

/* ---------------- Offsets SYSMGR (en palabras) ---------------------------- */
#define R_GENERALIO7     (0x49C/4)  /* trace_d6: 1 = I2C0.SDA */
#define R_GENERALIO8     (0x4A0/4)  /* trace_d7: 1 = I2C0.SCL */
#define R_I2C0USEFPGA    (0x704/4)  /* 0 = I2C0 usa pines HPS */

#define ADXL345_I2C_ADDR 0x53       /* ALT_ADDRESS a GND en la DE10 */

/* Espera acotada: MAX_ESPERA iteraciones de udelay(10) -> max ~50 ms */
#define MAX_ESPERA 5000

#if ADXL345_HW_STUB
static int s_tick = 0;
#endif

/* ===========================================================================
 * Helpers I2C0 (espera acotada + diagnostico)
 * =========================================================================== */
#if !ADXL345_HW_STUB
static int esperar_rx(void)
{
    int i;
    for (i = 0; i < MAX_ESPERA; i++) {
        if (I2C0_ptr[R_RXFLR] > 0) return 0;
        udelay(10);
    }
    printk(KERN_WARNING "[gsensor] timeout I2C (TX_ABRT_SOURCE=0x%08X)\n",
           (unsigned)I2C0_ptr[R_TX_ABRT_SRC]);
    (void)I2C0_ptr[R_CLR_TX_ABRT];  /* leerlo limpia el abort */
    return -1;
}
#endif

/* ----------------------------------------------------------- Pinmux / I2C0 */
void Pinmux_Config(void)
{
#if ADXL345_HW_STUB
    printk(KERN_INFO "[gsensor] Pinmux_Config (STUB)\n");
#else
    SYSMGR_ptr[R_I2C0USEFPGA] = 0;   /* I2C0 usa los pines del HPS */
    SYSMGR_ptr[R_GENERALIO7]  = 1;   /* trace_d6 -> I2C0.SDA       */
    SYSMGR_ptr[R_GENERALIO8]  = 1;   /* trace_d7 -> I2C0.SCL       */
#endif
}

void I2C0_Init(void)
{
#if ADXL345_HW_STUB
    printk(KERN_INFO "[gsensor] I2C0_Init (STUB)\n");
#else
    int i;

    /* Abortar transmisiones en curso y deshabilitar el controlador */
    I2C0_ptr[R_ENABLE] = 2;
    for (i = 0; i < MAX_ESPERA; i++) {
        if ((I2C0_ptr[R_ENABLE_STATUS] & 0x1) == 0) break;
        udelay(10);
    }
    if (i == MAX_ESPERA)
        printk(KERN_ERR "[gsensor] I2C0 no se deshabilita\n");

    /* Master, 7 bits, fast mode (400 kb/s), restart habilitado */
    I2C0_ptr[R_CON] = 0x65;
    I2C0_ptr[R_TAR] = ADXL345_I2C_ADDR;

    /* SCL ~400 kHz con reloj l4_sp de 100 MHz (igual que el tutorial) */
    I2C0_ptr[R_FS_SCL_HCNT] = 60 + 30;
    I2C0_ptr[R_FS_SCL_LCNT] = 130 + 30;

    I2C0_ptr[R_ENABLE] = 1;
    for (i = 0; i < MAX_ESPERA; i++) {
        if ((I2C0_ptr[R_ENABLE_STATUS] & 0x1) == 1) break;
        udelay(10);
    }
    if (i == MAX_ESPERA)
        printk(KERN_ERR "[gsensor] I2C0 no se habilita\n");
#endif
}

/* ------------------------------------------------------------ ADXL345 regs
 * 0x400 en DATA_CMD = START/RESTART antes de ese byte
 * 0x100 en DATA_CMD = comando de lectura de un byte                        */
void ADXL345_REG_WRITE(u8 address, u8 value)
{
#if ADXL345_HW_STUB
    (void)address; (void)value;
#else
    I2C0_ptr[R_DATA_CMD] = address + 0x400;
    I2C0_ptr[R_DATA_CMD] = value;
#endif
}

void ADXL345_REG_READ(u8 address, u8 *value)
{
#if ADXL345_HW_STUB
    (void)address;
    if (value) *value = 0;
#else
    I2C0_ptr[R_DATA_CMD] = address + 0x400;
    I2C0_ptr[R_DATA_CMD] = 0x100;
    if (esperar_rx() != 0) { if (value) *value = 0; return; }
    if (value) *value = I2C0_ptr[R_DATA_CMD] & 0xFF;
#endif
}

void ADXL345_REG_MULTI_READ(u8 address, u8 values[], u8 len)
{
#if ADXL345_HW_STUB
    u8 i;
    (void)address;
    for (i = 0; i < len; i++) values[i] = 0;
#else
    int enviados, recibidos = 0, intentos = 0;

    I2C0_ptr[R_DATA_CMD] = address + 0x400;
    for (enviados = 0; enviados < len; enviados++)
        I2C0_ptr[R_DATA_CMD] = 0x100;

    while (recibidos < len) {
        if (I2C0_ptr[R_RXFLR] > 0) {
            values[recibidos++] = I2C0_ptr[R_DATA_CMD] & 0xFF;
            intentos = 0;
        } else {
            if (++intentos > MAX_ESPERA) {
                printk(KERN_WARNING "[gsensor] timeout en MULTI_READ "
                       "(TX_ABRT_SOURCE=0x%08X)\n",
                       (unsigned)I2C0_ptr[R_TX_ABRT_SRC]);
                (void)I2C0_ptr[R_CLR_TX_ABRT];
                while (recibidos < len) values[recibidos++] = 0;
                return;
            }
            udelay(10);
        }
    }
#endif
}

/* --------------------------------------------------------------- ADXL345 API */
void ADXL345_Init(void)
{
#if ADXL345_HW_STUB
    printk(KERN_INFO "[gsensor] ADXL345_Init (STUB)\n");
#else
    /* Para vibracion: full resolution +/-16g (3.9 mg/LSB) a 200 Hz,
     * a juego con el muestreo de 200 Hz del hilo de adquisicion. */
    ADXL345_REG_WRITE(ADXL345_REG_DATA_FORMAT,
                      XL345_RANGE_16G | XL345_FULL_RESOLUTION);
    ADXL345_REG_WRITE(ADXL345_REG_BW_RATE, XL345_RATE_200);
    ADXL345_REG_WRITE(ADXL345_REG_POWER_CTL, XL345_STANDBY);
    ADXL345_REG_WRITE(ADXL345_REG_POWER_CTL, XL345_MEASURE);
#endif
}

void ADXL345_XYZ_Read(s16 xyz[3])
{
#if ADXL345_HW_STUB
    /* Datos sinteticos para depurar la infraestructura del driver */
    int vib;
    s_tick++;
    vib = ((s_tick / 50) % 2) ? 250 : 30;
    xyz[0] = (s16)((s_tick % 7) * vib / 6);
    xyz[1] = (s16)((s_tick % 5) * vib / 4);
    xyz[2] = (s16)(255 + (s_tick % 3));
#else
    u8 raw[6];
    ADXL345_REG_MULTI_READ(ADXL345_REG_DATAX0, raw, 6);
    /* full resolution: justificado a la derecha con extension de signo */
    xyz[0] = (s16)((raw[1] << 8) | raw[0]);
    xyz[1] = (s16)((raw[3] << 8) | raw[2]);
    xyz[2] = (s16)((raw[5] << 8) | raw[4]);
#endif
}

void ADXL345_IdRead(u8 *id)
{
#if ADXL345_HW_STUB
    if (id) *id = 0xE5;
#else
    ADXL345_REG_READ(ADXL345_REG_DEVID, id);
#endif
}

int ADXL345_IsDataReady(void)
{
#if ADXL345_HW_STUB
    return 1;
#else
    u8 src = 0;
    ADXL345_REG_READ(ADXL345_REG_INT_SOURCE, &src);
    return (src & XL345_DATAREADY) ? 1 : 0;
#endif
}

int ADXL345_Scale(void)
{
    /* Full resolution: ~3.9 mg/LSB en cualquier rango -> redondeamos a 4.
     * (Si se cambia ADXL345_Init a 10 bits fijos, ajustar: 16g -> 31) */
    return 4;
}
