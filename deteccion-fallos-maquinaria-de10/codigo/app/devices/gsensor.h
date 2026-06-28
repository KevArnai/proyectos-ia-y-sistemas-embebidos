/* =========================================================================
 * gsensor.h - Interfaz de USUARIO al acelerometro ADXL345
 *
 * Habla con el modulo de kernel /dev/gsensor (ver kernel/gsensor/).
 * El driver devuelve lineas con el formato:   R XXXX YYYY ZZZZ SS
 *   R    = 1 si hay dato nuevo, 0 si es dato viejo
 *   XYZ  = aceleracion en cada eje (signo incluido)
 *   SS   = factor de escala en mg/LSB
 *
 * En MODO_SIMULACION genera vibraciones sinteticas para probar la logica
 * sin hardware.
 * ========================================================================= */
#ifndef GSENSOR_H
#define GSENSOR_H

typedef struct {
    int x, y, z;     /* aceleracion en mg (ya escalada) */
    int escala;      /* mg/LSB */
    int nuevo;       /* 1 = lectura nueva, 0 = repetida */
} muestra_accel_t;

/* Abre /dev/gsensor. Devuelve 0 en exito, -1 en error. */
int  gsensor_init(void);

/* Lee una muestra. Devuelve 0 en exito, -1 en error. */
int  gsensor_leer(muestra_accel_t *m);

/* Cierra el dispositivo. */
void gsensor_close(void);

#endif /* GSENSOR_H */
