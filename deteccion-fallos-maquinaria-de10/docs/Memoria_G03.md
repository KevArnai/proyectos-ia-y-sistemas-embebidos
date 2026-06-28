# Sistema de Detección de Fallos en Maquinaria Industrial

**Buses y Comunicaciones en Sistemas Empotrados**

| | |
|---|---|
| **Autor** | Kevin Arancibia Calderón |
| **Grupo** | G03 |
| **Plataforma** | Terasic DE10-Standard (Cyclone V SoC: ARM Cortex-A9 + FPGA) · Linux 3.13 |

---

## 1. Introducción y objetivos

El objetivo del proyecto es la **detección temprana de fallos mecánicos** en maquinaria
industrial mediante el **análisis continuo de vibraciones**. El sistema lee el acelerómetro
integrado en la placa (ADXL345), calcula en tiempo real el nivel de vibración y, cuando éste
supera un umbral configurable, genera una **alerta** que se muestra en el LCD, se notifica de
forma inalámbrica por **Bluetooth BLE** a un supervisor y se registra como evento.

El sistema se ejecuta sobre la **DE10-Standard**, que integra un procesador ARM Cortex-A9 de
doble núcleo (HPS) y una FPGA Cyclone V en un mismo chip, bajo Linux. El acceso al hardware
combina un **módulo del kernel** (acelerómetro por I²C) y una **aplicación de usuario
multihilo** que centraliza la lógica.

El proyecto cumple los requisitos mínimos del pliego: **≥4 dispositivos de laboratorio**
(acelerómetro, ADC, LCD, UART), **un módulo de kernel** y la **comunicación BLE obligatoria**.

## 2. Especificaciones finales y cambios durante el desarrollo

Respecto a la propuesta inicial, los cambios introducidos durante el desarrollo fueron:

| Cambio | Motivo |
|---|---|
| El **panel táctil** del LT24 pasa de obligatorio a **extensión opcional** | Reducir el riesgo del núcleo entregable; los mínimos se cumplen sin él. El ajuste de umbral se hace con el **joystick** (ADC) en su lugar. |
| El centro del **joystick se autocalibra** al arrancar (no se asume reposo = 2048) | En placa se comprobó que el joystick no descansa en el centro exacto de la escala; leer su reposo al inicio hace el ajuste robusto ante cualquier joystick. |
| El acelerómetro se configura en **full-resolution a 200 Hz** (≈4 mg/LSB) | La detección de vibración necesita más ancho de banda y resolución que la configuración por defecto del Lab2 (12.5 Hz / 10 bits). |
| Métrica de vibración = **RMS de la componente AC** (se resta la media por eje) | Elimina la gravedad y cualquier offset de continua, dejando solo la vibración real. |

**Dispositivos finales integrados:**

| Dispositivo | Función | Acceso |
|---|---|---|
| **Acelerómetro ADXL345** | Adquisición de vibración (X, Y, Z) | Módulo de kernel `/dev/gsensor` (I²C0 del HPS) |
| **ADC LTC2308 (joystick)** | Ajuste del umbral de alerta en caliente | SPI sobre el puente ligero (LW) |
| **LCD LT24 (ILI9341)** | Interfaz: estado del sistema y nivel de vibración | Puente ligero (LW) |
| **UART (FPGA)** | Registro de eventos / logs | Puente ligero (LW) |
| **Bluetooth BLE RN4020** | Notificación inalámbrica al supervisor | Puerto serie `/dev/ttyUSB0` (comandos AT) |

## 3. Arquitectura del sistema

El sistema se divide en dos espacios de ejecución. En el **espacio del kernel** reside un módulo
que gestiona el acelerómetro por I²C y lo expone como `/dev/gsensor`. En el **espacio de
usuario**, una aplicación multihilo (`main.c`) abre los dispositivos, mapea el puente ligero
para el resto de periféricos y coordina todo el comportamiento.

### 3.1. Métodos de acceso al hardware

Se emplean los dos mecanismos vistos en la asignatura:

- **Módulo del kernel:** mapea los registros físicos del controlador I²C0 del HPS
  (`0xFFC04000`) y del System Manager (`0xFFD08000`) con `ioremap()`, configura el *pinmux*
  para rutar el I²C0 a los pines del HPS y ofrece el acceso como dispositivo de carácter.
- **Aplicación de usuario:** accede a los periféricos del puente ligero (ADC, LCD, UART)
  mediante `mmap()` sobre `/dev/mem`, con un **único mapeo** del puente compartido
  (`0xFF200000`), y al acelerómetro a través de `/dev/gsensor`.

### 3.2. Modelo de hilos

La lógica se reparte en **cuatro hilos POSIX**, uno por responsabilidad, de modo que ningún
dispositivo se accede desde dos hilos a la vez. El único estado compartido (`sistema_t`:
nivel RMS, umbral, modo de alerta) se protege con un **mutex**.

| Hilo | Periférico | Función |
|---|---|---|
| **Adquisición** | Acelerómetro | Lee X/Y/Z, calcula el RMS y detecta el cruce de umbral |
| **Interfaz** | LCD | Pinta el estado (NORMAL / ALERTA) y el nivel de vibración |
| **Configuración** | ADC (potenciómetro) | Ajusta el umbral de alerta en tiempo real |
| **Comunicación** | UART + BLE | Registra el evento y notifica al supervisor en el flanco de alerta |

## 4. Módulo del kernel (`/dev/gsensor`)

El módulo mapea los registros del I²C0 y del System Manager, configura el *pinmux*
(`I2C0USEFPGA=0`, `GENERALIO7/8=1`), inicializa el controlador I²C0 (maestro, 7 bits, *fast
mode* 400 kHz) y el ADXL345 (full-resolution, ±16 g, 200 Hz). Al cargarse comprueba el
identificador del sensor (**DEVID = 0xE5**) para diagnóstico inmediato.

Una lectura de `/dev/gsensor` devuelve una línea con el formato `R X Y Z SS`, donde `R` indica
si el dato es nuevo, `X/Y/Z` son las cuentas con signo de cada eje y `SS` el factor de escala
en mg/LSB. Todas las esperas del bus I²C están **acotadas** (un módulo de kernel no debe
colgarse nunca): ante un fallo se vuelca el registro de diagnóstico `TX_ABRT_SOURCE` y se
limpia la condición de error.

## 5. Aplicación de usuario (`main.c`)

La aplicación inicializa los periféricos, lanza los cuatro hilos y ejecuta una **máquina de
estados** con dos modos: **MONITORIZACIÓN (NORMAL)** y **ALERTA**. La transición usa
**histéresis** para evitar parpadeos cuando la vibración oscila alrededor del umbral:

- Se pasa a **ALERTA** cuando el RMS supera el umbral.
- Se vuelve a **NORMAL** cuando el RMS baja del umbral menos un margen de histéresis.

En el **flanco** de entrada a ALERTA, el hilo de comunicación registra el evento (fichero de
log + UART) y lo notifica **una sola vez** por BLE, evitando avisos repetidos. El nivel de
vibración se publica además periódicamente por BLE para monitorización remota. Con **Ctrl+C**,
un manejador de señal cierra los hilos, los dispositivos y los mapeos de forma ordenada.

## 6. Detección de vibración (algoritmo)

La señal del acelerómetro contiene una componente de continua (la gravedad, ~1 g en el eje Z)
sobre la que se superpone la vibración. Para aislar la vibración, sobre una **ventana
deslizante** de las últimas N muestras se calcula la media de cada eje (la componente DC) y se
obtiene el **valor RMS de la desviación respecto a esa media** (la componente AC):

```
RMS = sqrt( (1/N) · Σ [ (xi−x̄)² + (yi−ȳ)² + (zi−z̄)² ] )
```

Este RMS, expresado en mg, es el indicador de vibración que se compara con el umbral. El umbral
es ajustable en caliente con el joystick leído por el ADC (control relativo con el centro autocalibrado), entre un mínimo y un máximo seguros.

## 7. Resultados de las pruebas

Las pruebas se realizaron sobre la DE10-Standard (kernel Linux **3.13.0**). Se validó
cada dispositivo de forma aislada y, finalmente, el sistema integrado. *(Las capturas
y fotos correspondientes se incluyen en el vídeo de demostración.)*

| Prueba | Resultado obtenido |
|---|---|
| Carga de `gsensor.ko` (`dmesg`) | `[gsensor] ADXL345 detectado (DEVID=0xE5)` · `/dev/gsensor listo`. El acceso al I²C0 funcionó a la primera, sin necesidad de liberar el bus. |
| Lectura en reposo (placa horizontal, full-resolution) | X≈0, Y≈0, **Z≈1016–1024 mg** (≈1 g de gravedad: ~256 cuentas × 4 mg/LSB). |
| Vibración manual del sensor | Al sacudir, el RMS sube y el estado pasa a **ALERTA**; al cesar, vuelve a NORMAL (histéresis). |
| Ajuste de umbral con el joystick | Mover el joystick **sube/baja la sensibilidad** (umbral) en tiempo real; se refleja en el LCD. |
| LCD LT24 | Relleno de colores correcto (sin inversión RGB) y **pantalla de estado**: banda **verde** (NORMAL) → **roja** (ALERTA), con barra de nivel y marca de umbral. |
| BLE (RN4020 → móvil) | Servicio privado creado; al escribir el valor con `SHW,0018,<hex>` el móvil (app *Microchip Bluetooth Data*) lo muestra. Notificación inalámbrica validada de extremo a extremo. |
| Registro de eventos | Línea `[ALERTA] <fecha> vibracion=… mg (umbral=…)` en `eventos.log`. |
| Cierre limpio (Ctrl+C) | Hilos y dispositivos cerrados de forma ordenada (`Cerrando...`). |

## 8. Problemas aparecidos y cómo se resolvieron

| Problema | Causa | Solución |
|---|---|---|
| El módulo de kernel no compilaba con tipos `uint8_t`/`int16_t` | El kernel (3.13) no garantiza los tipos C99 de 8/16/32 bits en espacio de kernel | Usar los tipos idiomáticos del kernel (`u8`, `s16`, `u32`) |
| Riesgo de *oops* del kernel si `ioremap()` fallaba | El módulo quedaba cargado con punteros NULL y el primer acceso provocaba un cuelgue | Hacer fallar el `insmod` limpiamente (liberando recursos) si el mapeo falla |
| Tras la primera lectura, `/dev/gsensor` «se quedaba mudo» | `lseek()` falla con `ESPIPE` en *char devices* sin `.llseek` | Patrón EOF: el driver reinicia el *offset* al entregar la línea, de modo que `cat` y la lectura en bucle funcionan sin `lseek` |
| El nivel de vibración salía ~4× pequeño y la alerta no saltaba | La app trataba las cuentas crudas del sensor como si fueran mg | Escalar las cuentas por el factor mg/LSB que entrega el driver |
| El módulo no compilaba al invocar `compilar.sh` (buscaba el Makefile en la raíz del proyecto) | El Makefile usaba `M=$(PWD)`, que con `make -C` apunta al directorio de la *shell*, no al del módulo | Usar `M=$(CURDIR)`, que sí respeta el `-C` |
| El joystick no respondía en los canales supuestos (0 y 1) | El joystick estaba cableado a **otros** canales del ADC (CH2 y CH4) | Un escáner de los 8 canales localizó los ejes (CH2/CH4); además el **centro se autocalibra** al arrancar, así funciona con cualquier reposo |
| El RN4020 perdía caracteres y el USB de la placa no lo mantenía estable | El RN4020 descarta ráfagas rápidas; y el controlador **USB-OTG de la placa (`dwc2`)** falla las transferencias a dispositivos USB-CDC (errores «non-dword aligned buffer» / `-110`), desconectando el módulo de forma intermitente | (1) Envío del comando AT **carácter a carácter** con pausa; (2) `cdc-acm` no venía en el kernel (`CONFIG_USB_ACM` desactivado) → **compilado desde la fuente del kernel** en la placa; (3) la app se hizo **robusta**: el BLE es no crítico (continúa sin él) y el `write` es **no bloqueante** (un fallo del USB no cuelga el sistema). El BLE se validó con el RN4020 conectado al PC. |

## 9. Instrucciones de compilación y ejecución

El proyecto incluye `compilar.sh`, `instalar.sh` y `desinstalar.sh`.

**Preparación de la placa (una vez por arranque):**
```sh
# 1. Bitstream que expone ADC/LCD/UART en el LW bridge
./configure-fpga.sh DE10_Standard_Computer_LTC_Touch_OK.rbf

# 2. (Para el BLE) driver USB-CDC + conectar el RN4020
insmod cdc-acm.ko        # compilado para este kernel (ver "Problemas")
ls /dev/ttyACM0          # debe aparecer el puerto del RN4020
```

**Compilar y ejecutar:**
```sh
./compilar.sh            # módulo de kernel (gsensor.ko) + aplicación
./instalar.sh            # carga gsensor.ko, comprueba /dev/gsensor y arranca la app
./desinstalar.sh         # (al terminar) descarga el módulo
```
Salir con **Ctrl+C** (cierre ordenado de hilos, dispositivos y mapeos).

> **Modo simulación:** `./compilar.sh sim` compila solo la aplicación en modo
> simulación, para validar toda la lógica (hilos, RMS, máquina de estados) en un PC
> sin la placa; el HMI, la UART y el BLE se vuelcan por consola.

**Bluetooth (app móvil):** instalar en el móvil **Microchip Bluetooth Data**. Abrir
**BLE Smart**, conectar con el módulo RN4020, entrar en el servicio privado y, en la
característica de vibración (UUID `1112…1F`), activar **Notify** (o pulsar **Read**).
El valor de vibración aparece al recibir las notificaciones del servidor (comando `SHW`).

## 10. Conclusiones

El sistema cumple todos los requisitos mínimos: detecta vibraciones anómalas en tiempo real
mediante el acelerómetro gestionado por un módulo de kernel, ajusta el umbral con el ADC,
informa al usuario por el LCD, registra los eventos por UART y notifica al supervisor por
Bluetooth BLE. El reparto entre **módulo del kernel** (acceso a hardware de bajo nivel) y
**aplicación de usuario multihilo** (lógica y coordinación) refleja los conceptos
fundamentales de la asignatura: E/S mapeada en memoria, traducción de direcciones físicas a
virtuales, comunicación por buses (I²C, SPI, UART) y comunicación inalámbrica (BLE).
