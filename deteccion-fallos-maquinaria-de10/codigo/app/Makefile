# =========================================================================
# Makefile - Aplicacion de usuario (multihilo)
# Sistema de Deteccion de Fallos en Maquinaria Industrial - Kevin Arancibia Calderón
#
# Compilacion (en la placa o cross):
#   make                -> compila en MODO SIMULACION (por defecto en config.h)
#   make PLACA=1        -> compila para hardware real (define MODO_SIMULACION=0)
#   make clean
# =========================================================================
CC      = gcc
# -std=gnu99: el gcc de las imagenes de placa suele ser antiguo (por defecto
#             gnu89) y rechaza 'for (int i...' sin esta opcion.
# -I: los headers viven en include/, hw/ y devices/
CFLAGS  = -Wall -O2 -std=gnu99 -Iinclude -Ihw -Idevices
LDFLAGS = -lpthread -lm

# Compilar para hardware real: anula MODO_SIMULACION a 0
ifdef PLACA
CFLAGS += -DMODO_SIMULACION=0
endif

TARGET = deteccion_fallos

SRCS = main.c \
       hw/lwbridge.c \
       devices/gsensor.c \
       devices/adc.c \
       devices/lcd.c \
       devices/uart.c \
       devices/ble.c \
       devices/serial.c

OBJS = $(SRCS:.c=.o)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $@ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: clean
