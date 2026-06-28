# Fase 0 — Checklist de verificación del entorno (en la placa)

Objetivo: **confirmar que el entorno está listo ANTES de escribir/depurar nada**.
Cada fallo aquí es un fallo que, si aparece más tarde, confunde muchísimo.
Hazla entera la primera vez que te sientes con la DE10-Standard.

> Convención: 💻 = comando a ejecutar en la placa · ✅ = resultado esperado ·
> ⚠️ = si falla, qué mirar. Apunta cualquier incidencia en `docs/memoria_notas.md`.

---

## 0. Arranque y acceso

- [ ] La placa arranca Linux y tienes consola (UART de debug / SSH / monitor).
- [ ] Eres root o tienes `sudo`.

💻 `whoami` · `uname -a`
✅ Devuelve usuario y versión de kernel ARM (anótala, la necesitas abajo).

---

## 1. Versión de kernel y HEADERS (crítico para el módulo)

💻
```sh
uname -r
ls -d /lib/modules/$(uname -r)/build
```
✅ La segunda orden **no** da "No such file or directory" → los headers existen.
⚠️ Si no existe `…/build`, **no se puede compilar el módulo de kernel**. Hay que
   instalar/copiar los kernel headers de la imagen. Es lo primero a resolver.
   (Apunta `uname -r` exacto: el código se compila contra esa versión.)

---

## 2. Compilación de un módulo de prueba (HelloModule3)

Prueba que la cadena de compilación de módulos funciona en ESTA imagen, con un
módulo conocido-bueno, antes de tocar el nuestro.

💻
```sh
tar xzf REF_HelloModule3.tgz      # está en solucion proyecto/referencia/
cd HelloModule3
make
sudo insmod hello.ko
ls -l /dev/hello
gcc test3.c -o test3 && ./test3
sudo rmmod hello
```
✅ `make` genera `hello.ko`, `insmod` no da error, aparece `/dev/hello`, `./test3` imprime.
⚠️ Si `make` falla → problema de headers (volver al punto 1).
   Si `insmod` da "Invalid module format" → headers de OTRA versión de kernel.

---

## 3. Bitstream de la FPGA cargado

Los controladores ADC/LCD/UART viven en la FPGA: hay que cargar el `.rbf` que
los expone en el LW bridge con los offsets de `address_map_arm_DE10.h`.

💻 (ruta típica en estas imágenes; ajusta si difiere)
```sh
ls /home/root/misc/                                   # ¿está el .rbf y program_fpga?
/home/root/misc/program_fpga /home/root/misc/DE10_Standard_Computer_LTC_Touch_OK.rbf
```
✅ El script reporta configuración OK de la FPGA.
⚠️ Si no tienes el `.rbf` en la placa, cópialo (está en `labs/`). Si `program_fpga`
   no existe, mira `labs/documentos y utilidades adicionales/program_fpga.txt`.
   NOTA: comprobar si hay que recargar el bitstream **en cada arranque**.

---

## 4. Acceso a memoria física (/dev/mem)

💻 `ls -l /dev/mem`
✅ Existe. La app accede con `sudo` (mmap del LW bridge).

---

## 5. Baseline: que los binarios de los labs YA funcionan

Antes de integrar, confirma que cada dispositivo responde por separado con
código ya probado (descarta problemas de hardware/bitstream):

- [ ] **ADC** (Lab3): compila y corre `adc_spi_linux` → muestra 8 canales; mueve
      el joystick y mira cambiar un canal.
- [ ] **LCD** (Lab6): corre el binario del Lab6 → la pantalla pinta algo.
- [ ] **UART** (Lab4): corre `hello_uart_linux` con un terminal a 115200-8N1.

✅ Cada uno responde. ⚠️ Si uno falla aquí, el problema es entorno/bitstream,
   **no** nuestro proyecto.

---

## 6. RN4020 / puerto serie BLE

💻 (con el RN4020 conectado por USB-FTDI)
```sh
dmesg | tail -20            # ¿detecta el conversor FTDI?
ls /dev/ttyUSB*             # ¿aparece /dev/ttyUSB0?
```
Si no aparece, cargar los módulos USB-serie (están en `labs/Lab8/`):
```sh
sudo insmod usbserial.ko
sudo insmod ftdi_sio.ko
ls /dev/ttyUSB*
```
Probar el módulo con minicom (115200-8-N-1, flow control HW):
```sh
minicom -D /dev/ttyUSB0 -b 115200
# escribe '+'  -> debe responder activando ECO; 'D' -> vuelca config
```
✅ Aparece `/dev/ttyUSB0` y el RN4020 responde a comandos AT.
⚠️ Confirmar que `/dev/ttyUSB0` es el RN4020 y **no colisiona** con el uso de la
   UART FPGA para logs (ver decisión en PENDIENTE).

---

## 7. Nuestro proyecto: simulación primero, hardware después

💻
```sh
cd "solucion proyecto"
./build.sh                 # SIMULACION: compila y corre en cualquier sitio
./app/deteccion_fallos     # deberías ver transicion NORMAL -> ALERTA
```
✅ Compila sin errores y la lógica funciona (la vibración sintética dispara alerta).

Luego, hardware real:
```sh
./build.sh placa           # compila app para hardware + módulo gsensor.ko
sudo ./run.sh              # carga gsensor.ko y lanza la app
```
- [ ] `gsensor.ko` compila e `insmod` OK (revisa `dmesg`).
- [ ] `cat /dev/gsensor` devuelve una línea `R XXXX YYYY ZZZZ SS`
      (de momento con datos del STUB → confirma que el char-driver va).

⚠️ Mientras `adxl345_hw.c` esté en STUB, los valores no son reales: este paso solo
   valida la **infraestructura** del driver. Los datos reales llegan al integrar
   los cuerpos I²C0 (ver PENDIENTE).

---

## Resumen de "puertas" (no avanzar si una falla)

1. Headers de kernel presentes (punto 1)
2. HelloModule compila y carga (punto 2)
3. Bitstream cargado y labs baseline OK (puntos 3–5)
4. `/dev/ttyUSB0` + RN4020 responde (punto 6)
5. Proyecto compila en simulación y `gsensor.ko` carga (punto 7)

Con estas 5 puertas en verde, el resto del trabajo es **integrar y depurar lógica**,
no pelearse con el entorno.
