/* =========================================================================
 * ble.h - Modulo Bluetooth Low Energy RN4020 (Microchip)
 *
 * El RN4020 se controla por comandos AT por puerto serie (Lab8). Usa la
 * libreria serial.c (serial_open/send/read/close).
 *
 * Estrategia de notificacion de alertas: se actualiza el valor de una
 * caracteristica privada del servidor GATT con el comando SHW/SUW, de modo
 * que el movil (app "Microchip Bluetooth Data" / nRF Connect) lo lea o
 * reciba por notificacion.
 *
 * NOTA: la configuracion inicial del RN4020 (SS/SR/PS/PC/R) se hace UNA vez
 * y se puede dejar grabada en el modulo. Aqui asumimos modulo ya configurado
 * y solo enviamos actualizaciones de valor. Ver docs/PENDIENTE.md.
 * ========================================================================= */
#ifndef BLE_H
#define BLE_H

int  ble_init(void);                 /* abre el puerto serie del RN4020 */

/* Notifica una alerta: envia magnitud de vibracion (mg) al supervisor BLE. */
void ble_notificar_alerta(int rms, int umbral);

/* Envia el estado/nivel periodico (para monitorizacion remota). */
void ble_actualizar_nivel(int rms);

void ble_close(void);

#endif /* BLE_H */
