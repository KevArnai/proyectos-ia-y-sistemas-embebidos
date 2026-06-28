/* =========================================================================
 * config.h - Configuracion central del proyecto
 * Sistema de Deteccion de Fallos en Maquinaria Industrial (DE10-Standard)
 * Kevin Arancibia Calderón
 *
 * Aqui se centralizan TODOS los parametros ajustables del proyecto:
 * nodos de dispositivo, puertos serie, umbrales, frecuencias de muestreo,
 * canales del ADC, etc. Tocar un parametro aqui afecta a todo el sistema.
 * ========================================================================= */
#ifndef CONFIG_H
#define CONFIG_H

/* -------------------------------------------------------------------------
 * MODO SIMULACION
 *   1 = la app NO accede al hardware real. El gsensor genera vibraciones
 *       sinteticas y LCD/ADC/UART/BLE solo imprimen lo que harian.
 *       Permite compilar y depurar TODA la logica (hilos, maquina de
 *       estados, RMS, umbrales) en un PC normal, sin la placa.  (Principio 3)
 *   0 = acceso real al hardware de la DE10-Standard (requiere sudo).
 * ------------------------------------------------------------------------- */
#ifndef MODO_SIMULACION
#define MODO_SIMULACION 1
#endif

/* -------------------------------------------------------------------------
 * Dispositivos
 * ------------------------------------------------------------------------- */
/* Modulo de kernel del acelerometro (Part II del Lab2 / embed_lab7) */
#define GSENSOR_DEV          "/dev/gsensor"

/* Modulo BLE RN4020. La placa PICtail lleva su propio puente USB-serie de
 * Microchip (driver cdc-acm) -> /dev/ttyACM0. Un FTDI externo seria
 * /dev/ttyUSB0. Confirmar en la placa con: ls /dev/ttyACM* /dev/ttyUSB* */
#define BLE_SERIAL_PORT      "/dev/ttyACM0"
/* La libreria serial.c usa cfsetospeed(), que espera la CONSTANTE termios
 * (B115200), no el entero 115200. Solo se usa en el camino de hardware real,
 * donde termios.h ya esta incluido (via serial.h). */
#define BLE_BAUDRATE         B115200

/* -------------------------------------------------------------------------
 * Adquisicion de vibracion (acelerometro ADXL345)
 * ------------------------------------------------------------------------- */
/* Periodo de muestreo del hilo de adquisicion (microsegundos).
 * 5 ms -> 200 muestras/s. Subir la frecuencia mejora la deteccion de
 * vibracion (ajustar tambien BW_RATE del ADXL345 en el modulo de kernel). */
#define MUESTREO_US          5000

/* Tamano de la ventana para el calculo de RMS (numero de muestras).
 * Ventana de 64 muestras @200 Hz ~= 320 ms de senal. */
#define VENTANA_RMS          64

/* -------------------------------------------------------------------------
 * Umbrales de alerta (en unidades de RMS de aceleracion, mg)
 *   - UMBRAL_DEFECTO: valor inicial al arrancar.
 *   - El operario lo ajusta en tiempo real con el joystick (ADC).
 *   - Rango configurable entre MIN y MAX.
 * ------------------------------------------------------------------------- */
#define UMBRAL_DEFECTO       300     /* mg RMS */
#define UMBRAL_MIN           50
#define UMBRAL_MAX           2000

/* Histeresis: la alerta no se desactiva hasta bajar de (umbral - HISTERESIS),
 * para evitar parpadeo de estado cerca del umbral. */
#define UMBRAL_HISTERESIS    40

/* -------------------------------------------------------------------------
 * ADC / Joystick (controlador SPI LTC2308)
 *   Un joystick analogico en una entrada del ADC ajusta el umbral de alerta.
 *   Control RELATIVO: mantener el joystick desviado sube/baja el umbral; al
 *   soltarlo (vuelve al centro por el muelle) el umbral se queda. El CENTRO
 *   se AUTOCALIBRA al arrancar (se lee el reposo), asi que funciona aunque el
 *   joystick no descanse exactamente en el medio de la escala.
 * ------------------------------------------------------------------------- */
#define ADC_CANAL_UMBRAL     2       /* eje X del joystick (validado en placa:
                                      * los ejes estan en CH2 y CH4, no 0/1)  */
#define JOY_ZONA_MUERTA      400     /* margen alrededor del centro (cod. ADC) */
#define JOY_PASO_UMBRAL      10      /* mg por tick fuera de la zona muerta   */

/* -------------------------------------------------------------------------
 * Pantalla LCD LT24 (240x320, controlador ILI9341)
 * ------------------------------------------------------------------------- */
#define LCD_ANCHO            240
#define LCD_ALTO             320

/* Colores RGB565 */
#define COLOR_NEGRO          0x0000
#define COLOR_BLANCO         0xFFFF
#define COLOR_ROJO           0xF800
#define COLOR_VERDE          0x07E0
#define COLOR_AZUL           0x001F
#define COLOR_AMARILLO       0xFFE0

/* -------------------------------------------------------------------------
 * Registro de eventos (logs)
 * ------------------------------------------------------------------------- */
#define LOG_FICHERO          "eventos.log"   /* log persistente en disco */
#define LOG_POR_UART         1               /* 1 = ademas, volcar por la UART FPGA */

/* -------------------------------------------------------------------------
 * Periodos de los hilos (microsegundos)
 * ------------------------------------------------------------------------- */
#define PERIODO_INTERFAZ_US      200000   /* refresco LCD: 5 Hz   */
#define PERIODO_CONFIG_US        100000   /* lectura joystick: 10 Hz */
#define PERIODO_COMUNIC_US       100000   /* gestion BLE/UART: 10 Hz */

#endif /* CONFIG_H */
