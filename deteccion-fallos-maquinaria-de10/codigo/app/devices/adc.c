/* =========================================================================
 * adc.c - ADC LTC2308 via controlador SPI Avalon (Lab3)
 * ========================================================================= */
#include "adc.h"
#include "config.h"
#include "lwbridge.h"
#include "address_map_arm_DE10.h"

#include <stdio.h>

#if !MODO_SIMULACION
#include "alt_types.h"
#include "altera_avalon_spi_regs.h"
#include "LTC2308.h"

static volatile int *SPI = NULL;   /* registros SPI del ADC */

/* Tabla de comandos single-ended, unipolar, modo normal (Lab3) */
static const unsigned canal_cmd[8] = {
    LTC2308_CH0 | LTC2308_UNIPOLAR_MODE | LTC2308_NORMAL_MODE,
    LTC2308_CH1 | LTC2308_UNIPOLAR_MODE | LTC2308_NORMAL_MODE,
    LTC2308_CH2 | LTC2308_UNIPOLAR_MODE | LTC2308_NORMAL_MODE,
    LTC2308_CH3 | LTC2308_UNIPOLAR_MODE | LTC2308_NORMAL_MODE,
    LTC2308_CH4 | LTC2308_UNIPOLAR_MODE | LTC2308_NORMAL_MODE,
    LTC2308_CH5 | LTC2308_UNIPOLAR_MODE | LTC2308_NORMAL_MODE,
    LTC2308_CH6 | LTC2308_UNIPOLAR_MODE | LTC2308_NORMAL_MODE,
    LTC2308_CH7 | LTC2308_UNIPOLAR_MODE | LTC2308_NORMAL_MODE,
};

/* Una conversion SPI (doble lectura la hace adc_leer_canal) */
static unsigned short read_LTC2308(unsigned short cmd)
{
    unsigned short status = 0;
    while (!(IORD_ALTERA_AVALON_SPI_STATUS(SPI) & ALTERA_AVALON_SPI_STATUS_TRDY_MSK));
    IOWR_ALTERA_AVALON_SPI_TXDATA(SPI, cmd);
    while (!(status & ALTERA_AVALON_SPI_STATUS_TMT_MSK))
        status = IORD_ALTERA_AVALON_SPI_STATUS(SPI);
    while (!(IORD_ALTERA_AVALON_SPI_STATUS(SPI) & ALTERA_AVALON_SPI_STATUS_RRDY_MSK));
    return (unsigned short)IORD_ALTERA_AVALON_SPI_RXDATA(SPI);
}
#endif /* !MODO_SIMULACION */

int adc_init(void)
{
#if MODO_SIMULACION
    printf("[adc] SIMULACION: joystick centrado.\n");
    return 0;
#else
    SPI = (volatile int *)lwbridge_ptr(ADC_SPI_BASE);
    if (!SPI) {
        fprintf(stderr, "[adc] ERROR: lwbridge no inicializado.\n");
        return -1;
    }
    IOWR_ALTERA_AVALON_SPI_SLAVE_SEL(SPI, 0x1);   /* CS0 */
    IOWR_ALTERA_AVALON_SPI_CONTROL(SPI, 0x00);
    IOWR_ALTERA_AVALON_SPI_STATUS(SPI, 0x00);
    return 0;
#endif
}

int adc_leer_canal(int canal)
{
    if (canal < 0 || canal > 7) return -1;
#if MODO_SIMULACION
    (void)canal;
    return 2048;   /* joystick en reposo (centro de escala) */
#else
    read_LTC2308(canal_cmd[canal]);                 /* 1a: descarta (pipeline) */
    return read_LTC2308(canal_cmd[canal]) & 0x0FFF; /* 2a: valida (12 bits)   */
#endif
}

void adc_close(void)
{
#if !MODO_SIMULACION
    SPI = NULL;
#endif
}
