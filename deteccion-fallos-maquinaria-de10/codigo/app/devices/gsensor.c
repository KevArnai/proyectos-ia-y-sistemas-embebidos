/* =========================================================================
 * gsensor.c - Interfaz de usuario al modulo de kernel /dev/gsensor
 * ========================================================================= */
#include "gsensor.h"
#include "config.h"

#include <stdio.h>
#include <string.h>

#if MODO_SIMULACION
#include <stdlib.h>
#include <math.h>
static unsigned long s_t = 0;   /* "tiempo" para la senal simulada */
#else
#include <unistd.h>
#include <fcntl.h>
static int s_fd = -1;
#endif

int gsensor_init(void)
{
#if MODO_SIMULACION
    printf("[gsensor] SIMULACION: generando vibracion sintetica.\n");
    s_t = 0;
    return 0;
#else
    s_fd = open(GSENSOR_DEV, O_RDONLY);
    if (s_fd == -1) {
        fprintf(stderr, "[gsensor] ERROR: no se pudo abrir %s "
                        "(modulo cargado? insmod gsensor.ko)\n", GSENSOR_DEV);
        return -1;
    }
    return 0;
#endif
}

int gsensor_leer(muestra_accel_t *m)
{
    if (!m) return -1;

#if MODO_SIMULACION
    /* Vibracion base suave + un "fallo" periodico (rafagas de alta amplitud)
     * para poder ver la transicion NORMAL -> ALERTA en simulacion. */
    s_t++;
    double base = 40.0 * sin(s_t * 0.30);             /* ruido normal ~40 mg */
    double fallo = ((s_t / 400) % 2) ? 500.0 : 0.0;   /* rafaga cada cierto tiempo */
    double burst = fallo * sin(s_t * 1.7);

    m->x = (int)(base + burst + (rand() % 20 - 10));
    m->y = (int)(0.7 * base + 0.6 * burst + (rand() % 20 - 10));
    m->z = 1000 + (int)(0.3 * burst);                 /* eje Z ~ 1g (gravedad) */
    m->escala = 1;   /* la simulacion ya genera mg directamente */
    m->nuevo = 1;
    return 0;
#else
    char buf[64];
    ssize_t n;

    /* Cada lectura devuelve una linea "R XXXX YYYY ZZZZ SS". El driver
     * entrega la linea y en la llamada siguiente devuelve EOF (0) a la vez
     * que reinicia su offset. Por eso, si recibimos 0, reintentamos UNA vez:
     * la segunda lectura ya regenera datos nuevos. (No usamos lseek: falla
     * con ESPIPE en char devices sin .llseek.) */
    n = read(s_fd, buf, sizeof(buf) - 1);
    if (n == 0)
        n = read(s_fd, buf, sizeof(buf) - 1);
    if (n <= 0) return -1;
    buf[n] = '\0';

    if (sscanf(buf, "%d %d %d %d %d",
               &m->nuevo, &m->x, &m->y, &m->z, &m->escala) != 5)
        return -1;

    /* El driver entrega CUENTAS CRUDAS + escala (mg/LSB). El resto de la
     * app trabaja en mg, asi que escalamos aqui (gsensor.h: "ya escalada").
     * Sin esto, el RMS saldria ~4x mas pequeno y el umbral nunca saltaria. */
    if (m->escala > 0) {
        m->x *= m->escala;
        m->y *= m->escala;
        m->z *= m->escala;
    }
    return 0;
#endif
}

void gsensor_close(void)
{
#if !MODO_SIMULACION
    if (s_fd != -1) close(s_fd);
    s_fd = -1;
#endif
}
