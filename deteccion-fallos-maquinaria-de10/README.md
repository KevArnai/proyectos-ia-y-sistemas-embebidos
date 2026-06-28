# Sistema de detección de fallos en maquinaria industrial (SoC DE10-Standard)

Proyecto de sistemas embebidos sobre la placa **Terasic DE10-Standard**
(Cyclone V SoC: ARM Cortex-A9 doble núcleo + FPGA, bajo Linux). Es, en esencia, un
sistema de **mantenimiento basado en condición (CbM)**: detección temprana de
fallos mecánicos mediante **análisis continuo de vibraciones**.

## Objetivo

Leer el acelerómetro de la placa (**ADXL345**), calcular en tiempo real el nivel de
vibración y, cuando supera un **umbral configurable**, generar una **alerta** que se
muestra en el LCD, se **notifica de forma inalámbrica por Bluetooth BLE** a un
supervisor y se registra como evento.

## Arquitectura

Dos niveles de ejecución:

- **Espacio de kernel:** módulo (`gsensor.ko`) que accede al acelerómetro por **I²C**
  (`ioremap`), gestionando el hardware de bajo nivel.
- **Espacio de usuario:** aplicación **multihilo (POSIX threads)** con estado
  compartido protegido por *mutex*. Regla de diseño: **cada periférico lo gestiona
  un único hilo**, evitando condiciones de carrera.

| Hilo | Periférico | Función |
|---|---|---|
| Adquisición | `/dev/gsensor` | Lee XYZ, calcula el **RMS de la componente AC** (resta la gravedad), decide NORMAL/ALERTA con histéresis. |
| Interfaz | LCD LT24 | Muestra estado (verde/rojo) y barra de nivel frente al umbral. |
| Configuración | ADC / joystick | Ajusta el umbral con el joystick (autocalibrado al arranque). |
| Comunicación | BLE + UART + log | En el flanco NORMAL→ALERTA registra el evento y lo notifica por BLE; publica el nivel periódicamente. |

## Detalles técnicos

- Acelerómetro en **full-resolution a 200 Hz** (mayor ancho de banda para vibración).
- Métrica de vibración = **RMS de la componente AC** (elimina gravedad y offset DC).
- Periféricos integrados: acelerómetro (I²C), ADC (LTC2308), LCD LT24, UART y
  **BLE (RN4020)**.

## Tecnologías

C · Linux embebido · módulos de kernel · I²C · multihilo POSIX · BLE / UART ·
procesado de señal (RMS).

---
*Proyecto desarrollado en equipo (Grupo G03) en el contexto de la asignatura de
buses y comunicaciones del Máster en Sistemas Embebidos (UPV/EHU).*
