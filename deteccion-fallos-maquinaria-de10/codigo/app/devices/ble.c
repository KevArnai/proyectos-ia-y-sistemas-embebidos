/* =========================================================================
 * ble.c - RN4020 BLE por puerto serie (Lab8)
 * ========================================================================= */
#include "ble.h"
#include "config.h"

#include <stdio.h>
#include <string.h>

#if !MODO_SIMULACION
#include "serial.h"     /* usa <termios.h>: solo se necesita en hardware real */
#endif

/* Handle de la caracteristica privada donde publicamos la vibracion.
 * CONFIRMADO en placa: la caracteristica privada (UUID 111213...1F, servicio
 * 11223344...) tiene su handle de VALOR en 0x0018 (el 0x0019 es el CCCD de
 * notify). Validado: 'SHW,0018,ABCD' muestra "AB CD" en el movil. */
#define BLE_HANDLE_VIBRACION   "0018"

#if !MODO_SIMULACION
#include <unistd.h>
#include <termios.h>
static int s_fd = -1;

/* Envia un comando AT al RN4020 (anade CR).
 * IMPORTANTE: el RN4020 pierde caracteres si le llega una rafaga rapida (lo
 * vimos en la configuracion: hizo falta un retardo por caracter). Por eso lo
 * enviamos CARACTER A CARACTER con una pausa, no de golpe. */
static void ble_cmd(const char *cmd)
{
    char linea[96];
    int n = snprintf(linea, sizeof(linea), "%s\r", cmd);
    int i;
    for (i = 0; i < n; i++) {
        serial_send(s_fd, &linea[i], 1);   /* un caracter cada vez */
        usleep(8000);                       /* ~8 ms por caracter   */
    }
    usleep(30000);   /* respiro entre comandos */
}
#endif

int ble_init(void)
{
#if MODO_SIMULACION
    printf("[ble] SIMULACION: las notificaciones BLE se vuelcan por consola.\n");
    return 0;
#else
    s_fd = serial_open(BLE_SERIAL_PORT, BLE_BAUDRATE);
    if (s_fd < 0) {
        fprintf(stderr, "[ble] ERROR: no se pudo abrir %s\n", BLE_SERIAL_PORT);
        return -1;
    }
    /* Se asume el RN4020 ya configurado como servidor con servicio privado.
     * (La configuracion inicial SS/SR/PS/PC/R se hace una vez con minicom.) */
    return 0;
#endif
}

/* Escribe 'valor' (16 bits) en la caracteristica de vibracion del servidor GATT.
 * Comando RN4020:  SHW,<handle>,<hex>  -> AOK */
static void ble_publicar(int valor)
{
    if (valor < 0) valor = 0;
    if (valor > 0xFFFF) valor = 0xFFFF;
#if MODO_SIMULACION
    printf("[BLE] SHW,%s,%04X  (vibracion=%d mg)\n", BLE_HANDLE_VIBRACION, valor, valor);
#else
    char cmd[64];
    snprintf(cmd, sizeof(cmd), "SHW,%s,%04X", BLE_HANDLE_VIBRACION, valor);
    ble_cmd(cmd);
#endif
}

void ble_notificar_alerta(int rms, int umbral)
{
#if MODO_SIMULACION
    printf("[BLE] >>> ALERTA enviada al supervisor: vibracion=%d mg (umbral=%d)\n",
           rms, umbral);
#else
    (void)umbral;
#endif
    ble_publicar(rms);
}

void ble_actualizar_nivel(int rms)
{
    ble_publicar(rms);
}

void ble_close(void)
{
#if !MODO_SIMULACION
    if (s_fd >= 0) serial_close(s_fd);
    s_fd = -1;
#endif
}
