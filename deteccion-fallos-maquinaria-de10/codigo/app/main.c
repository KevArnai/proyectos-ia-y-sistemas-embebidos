/* =========================================================================
 * main.c - Sistema de Deteccion de Fallos en Maquinaria Industrial
 * Kevin Arancibia Calderón - Buses y Comunicaciones en Sistemas Empotrados (DE10-Standard)
 *
 * Arquitectura multihilo (POSIX threads). Cada periferico lo gestiona UN
 * solo hilo, de modo que no hay carreras a nivel de dispositivo; solo el
 * estado compartido del sistema (sistema_t) va protegido por mutex.
 *
 *   Hilo ADQUISICION  (gsensor) : lee el acelerometro, calcula RMS, detecta
 *                                 cruce de umbral -> fija el modo del sistema.
 *   Hilo INTERFAZ     (LCD)     : pinta el panel de estado/nivel.
 *   Hilo CONFIGURACION(ADC/joy) : ajusta el umbral con el joystick.
 *   Hilo COMUNICACION (BLE+UART): en el flanco a ALERTA registra el evento
 *                                 (fichero + UART) y notifica por BLE.
 *
 * Modos: MONITORIZACION (NORMAL) y ALERTA ACTIVA. Transicion con histeresis.
 * ========================================================================= */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <signal.h>
#include <unistd.h>
#include <pthread.h>

#include "config.h"
#include "lwbridge.h"
#include "gsensor.h"
#include "adc.h"
#include "lcd.h"
#include "uart.h"
#include "ble.h"

/* ------------------------------------------------------------------ Estado */
typedef struct {
    int  rms;            /* nivel de vibracion actual (mg RMS)        */
    int  umbral;         /* umbral de alerta (mg RMS)                 */
    int  en_alerta;      /* 0 = NORMAL, 1 = ALERTA                    */
    int  silenciado;     /* 1 = alerta reconocida (no re-notificar)   */
    char ultimo_evento[64];
    pthread_mutex_t mtx;
} sistema_t;

static sistema_t sys;
static volatile sig_atomic_t corriendo = 1;

static void manejar_sigint(int s) { (void)s; corriendo = 0; }

/* Marca de tiempo "YYYY-MM-DD HH:MM:SS" */
static void timestamp(char *buf, size_t n)
{
    time_t t = time(NULL);
    struct tm *lt = localtime(&t);
    strftime(buf, n, "%Y-%m-%d %H:%M:%S", lt);
}

/* ============================================================ HILO ADQUISICION */
static void *hilo_adquisicion(void *arg)
{
    (void)arg;
    static int bx[VENTANA_RMS], by[VENTANA_RMS], bz[VENTANA_RMS];
    int idx = 0, llenos = 0;
    muestra_accel_t m;

    while (corriendo) {
        if (gsensor_leer(&m) == 0 && m.nuevo) {
            bx[idx] = m.x; by[idx] = m.y; bz[idx] = m.z;
            idx = (idx + 1) % VENTANA_RMS;
            if (llenos < VENTANA_RMS) llenos++;

            /* Media por eje (componente DC = gravedad) */
            long sx = 0, sy = 0, sz = 0;
            for (int i = 0; i < llenos; i++) { sx += bx[i]; sy += by[i]; sz += bz[i]; }
            double mx = (double)sx / llenos, my = (double)sy / llenos, mz = (double)sz / llenos;

            /* RMS de la desviacion respecto a la media (componente AC = vibracion) */
            double acc = 0.0;
            for (int i = 0; i < llenos; i++) {
                double dx = bx[i] - mx, dy = by[i] - my, dz = bz[i] - mz;
                acc += dx*dx + dy*dy + dz*dz;
            }
            int rms = (int)sqrt(acc / llenos);

            pthread_mutex_lock(&sys.mtx);
            sys.rms = rms;
            if (!sys.en_alerta && rms > sys.umbral) {
                sys.en_alerta = 1;
                sys.silenciado = 0;
                char ts[32]; timestamp(ts, sizeof(ts));
                snprintf(sys.ultimo_evento, sizeof(sys.ultimo_evento),
                         "%s  vibracion=%d mg (umbral=%d)", ts, rms, sys.umbral);
            } else if (sys.en_alerta && rms < (sys.umbral - UMBRAL_HISTERESIS)) {
                sys.en_alerta = 0;
            }
            pthread_mutex_unlock(&sys.mtx);
        }
        usleep(MUESTREO_US);
    }
    return NULL;
}

/* ============================================================== HILO INTERFAZ */
static void *hilo_interfaz(void *arg)
{
    (void)arg;
    while (corriendo) {
        int rms, umbral, alerta;
        pthread_mutex_lock(&sys.mtx);
        rms = sys.rms; umbral = sys.umbral; alerta = sys.en_alerta;
        pthread_mutex_unlock(&sys.mtx);

        lcd_mostrar_estado(alerta, rms, umbral);
        usleep(PERIODO_INTERFAZ_US);
    }
    return NULL;
}

/* ========================================================= HILO CONFIGURACION */
static void *hilo_configuracion(void *arg)
{
    (void)arg;
    /* Autocalibracion del centro: el joystick puede no descansar en 2048.
     * Leemos su posicion en reposo al arrancar y la usamos como referencia. */
    int centro = adc_leer_canal(ADC_CANAL_UMBRAL);
    if (centro < 0) centro = 2048;

    while (corriendo) {
        int v = adc_leer_canal(ADC_CANAL_UMBRAL);   /* 0..4095 */
        if (v >= 0) {
            int delta = v - centro;
            /* Control relativo: fuera de la zona muerta el umbral sube o baja
             * mientras el joystick siga desviado; centrado, se queda igual. */
            if (delta > JOY_ZONA_MUERTA || delta < -JOY_ZONA_MUERTA) {
                int paso = (delta > 0) ? JOY_PASO_UMBRAL : -JOY_PASO_UMBRAL;
                pthread_mutex_lock(&sys.mtx);
                sys.umbral += paso;
                if (sys.umbral < UMBRAL_MIN) sys.umbral = UMBRAL_MIN;
                if (sys.umbral > UMBRAL_MAX) sys.umbral = UMBRAL_MAX;
                pthread_mutex_unlock(&sys.mtx);
            }
        }
        usleep(PERIODO_CONFIG_US);
    }
    return NULL;
}

/* ========================================================== HILO COMUNICACION */
static void *hilo_comunicacion(void *arg)
{
    (void)arg;
    FILE *logf = fopen(LOG_FICHERO, "a");
    int alerta_prev = 0;
    int contador_nivel = 0;

    while (corriendo) {
        int rms, umbral, alerta, silenciado;
        char evento[64];

        pthread_mutex_lock(&sys.mtx);
        rms = sys.rms; umbral = sys.umbral;
        alerta = sys.en_alerta; silenciado = sys.silenciado;
        strncpy(evento, sys.ultimo_evento, sizeof(evento));
        evento[sizeof(evento)-1] = '\0';
        pthread_mutex_unlock(&sys.mtx);

        /* Flanco NORMAL -> ALERTA: registrar y notificar una vez */
        if (alerta && !alerta_prev && !silenciado) {
            char linea[128];
            snprintf(linea, sizeof(linea), "[ALERTA] %s\n", evento);

            if (logf) { fputs(linea, logf); fflush(logf); }
#if LOG_POR_UART
            uart_puts(linea);
#endif
            ble_notificar_alerta(rms, umbral);
        }

        /* Actualizacion periodica de nivel por BLE (monitorizacion remota) */
        if (++contador_nivel >= 10) {     /* ~1 vez/seg con periodo 100ms */
            contador_nivel = 0;
            ble_actualizar_nivel(rms);
        }

        alerta_prev = alerta;
        usleep(PERIODO_COMUNIC_US);
    }

    if (logf) fclose(logf);
    return NULL;
}

/* ===================================================================== MAIN */
int main(void)
{
    pthread_t t_adq, t_int, t_cfg, t_com;

    printf("=== Sistema de Deteccion de Fallos en Maquinaria Industrial ===\n");
    printf("    Kevin Arancibia Calderón - DE10-Standard%s\n\n",
           MODO_SIMULACION ? "  [MODO SIMULACION]" : "");

    signal(SIGINT, manejar_sigint);

    /* Estado inicial */
    memset(&sys, 0, sizeof(sys));
    sys.umbral = UMBRAL_DEFECTO;
    pthread_mutex_init(&sys.mtx, NULL);
    strcpy(sys.ultimo_evento, "(sin eventos)");

    /* Inicializacion de hardware (un solo mapeo del LW bridge para ADC/LCD/UART) */
    if (lwbridge_init() != 0) return EXIT_FAILURE;
    if (gsensor_init() != 0) { lwbridge_close(); return EXIT_FAILURE; }
    if (adc_init()  != 0) goto fin;
    if (lcd_init()  != 0) goto fin;
    if (uart_init() != 0) goto fin;
    /* El BLE no es critico para el nucleo: si el RN4020 no esta listo
     * (/dev/ttyACM0), se avisa y se continua sin notificaciones inalambricas. */
    if (ble_init()  != 0)
        fprintf(stderr, "[main] AVISO: BLE no disponible; "
                        "se continua sin notificaciones.\n");

    uart_puts("[INFO] Sistema iniciado. Monitorizacion en curso.\n");

    /* Lanzar hilos */
    pthread_create(&t_adq, NULL, hilo_adquisicion,   NULL);
    pthread_create(&t_int, NULL, hilo_interfaz,      NULL);
    pthread_create(&t_cfg, NULL, hilo_configuracion, NULL);
    pthread_create(&t_com, NULL, hilo_comunicacion,  NULL);

    printf("Monitorizando... (Ctrl+C para salir)\n\n");

    pthread_join(t_adq, NULL);
    pthread_join(t_int, NULL);
    pthread_join(t_cfg, NULL);
    pthread_join(t_com, NULL);

fin:
    printf("\nCerrando...\n");
    ble_close();
    uart_close();
    lcd_close();
    adc_close();
    gsensor_close();
    lwbridge_close();
    pthread_mutex_destroy(&sys.mtx);
    return EXIT_SUCCESS;
}
