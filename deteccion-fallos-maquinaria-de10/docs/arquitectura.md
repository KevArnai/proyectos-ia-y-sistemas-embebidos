# Arquitectura del software

## Visión general

Dos niveles, como exige el pliego (kernel + usuario + hilos):

```
                         ESPACIO DE USUARIO (app/deteccion_fallos)
   ┌───────────────────────────────────────────────────────────────────┐
   │                      sistema_t  (estado compartido, mutex)          │
   │            rms · umbral · en_alerta · silenciado · evento           │
   └───────────────────────────────────────────────────────────────────┘
        ▲ADQUISICION     │INTERFAZ        │CONFIGURACION    │COMUNICACION
        │                ▼                ▼                 ▼
   /dev/gsensor      LCD LT24         ADC LTC2308       BLE RN4020 + UART
   (módulo kernel)   (LW bridge)      (LW bridge)       (ttyUSB0 + LW bridge)
        │
   ┌────┴───────────────────────────────────────────────────────────────┐
   │  ESPACIO DE KERNEL:  gsensor.ko  →  ioremap(I2C0 0xFFC04000,         │
   │                                              SYSMGR 0xFFD08000)      │
   └─────────────────────────────────────────────────────────────────────┘
```

## Hilos (POSIX threads)

Regla de diseño clave: **cada periférico lo toca UN solo hilo**, así no hay
carreras a nivel de dispositivo. Lo único compartido es `sistema_t`, protegido
por un mutex (secciones críticas muy cortas).

| Hilo | Periférico | Función |
|---|---|---|
| `hilo_adquisicion` | `/dev/gsensor` | Lee XYZ, mantiene ventana, calcula **RMS** de la componente AC (resta la media = quita la gravedad), decide modo NORMAL/ALERTA con histéresis. |
| `hilo_interfaz` | LCD LT24 | Pinta banda de estado (verde/rojo) y barra de nivel vs umbral. |
| `hilo_configuracion` | ADC/joystick | Sube/baja el umbral según el eje Y del joystick (zona muerta central). |
| `hilo_comunicacion` | BLE + UART + fichero | En el flanco NORMAL→ALERTA registra el evento (log + UART) y notifica por BLE; además publica el nivel periódicamente. |

## Máquina de estados

```
        rms > umbral
 NORMAL ───────────────►  ALERTA
   ▲                        │
   └────────────────────────┘
     rms < umbral − HISTÉRESIS
```

- **NORMAL (Monitorización):** registro continuo del nivel de vibración.
- **ALERTA:** al cruzar el umbral se captura *timestamp + magnitud*, se muestra
  en LCD (rojo), se envía notificación BLE y se escribe un log por UART/fichero.
- **Histéresis** (`UMBRAL_HISTERESIS`) para evitar parpadeo cerca del umbral.
- `silenciado`: hook para reconocer/silenciar la alerta (se cableará a un botón
  KEY, pulsación de joystick o comando BLE; ver PENDIENTE).

## Cálculo de la vibración (RMS)

Sobre una ventana de `VENTANA_RMS` muestras se calcula la media por eje
(componente DC ≈ gravedad) y luego el RMS de las desviaciones:

```
rms = sqrt( (1/N) · Σ (dx² + dy² + dz²) )      con  d_ = muestra − media
```

Esto da una métrica de vibración robusta e independiente de la orientación
(la gravedad se cancela al restar la media).

## Acceso a hardware

- **LW bridge (`0xFF200000`)**: ADC, LCD y UART FPGA → **un único `mmap`**
  (`hw/lwbridge.c`); cada dispositivo suma su offset (`ADC_SPI_BASE`,
  `LT24_CONTROLLER_0_BASE`, `ALTERA_UART_BASE`).
- **G-Sensor**: cuelga del **I²C0 del HPS** (`0xFFC04000`) + System Manager
  (`0xFFD08000`) → se gestiona en el **módulo de kernel** con `ioremap`.
- **BLE RN4020**: puerto serie `/dev/ttyUSB0` con `termios` (librería `serial.c`).

## Modo simulación

`MODO_SIMULACION` (en `config.h`) desacopla la lógica del hardware: el gsensor
genera vibración sintética y los demás módulos imprimen lo que harían. Permite
depurar **toda** la concurrencia y la máquina de estados en un PC, antes de
tocar la placa (reduce el cuello de botella de pruebas en hardware).
