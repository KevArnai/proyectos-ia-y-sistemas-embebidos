# =========================================================================
# Makefile - Modulo de kernel del acelerometro (/dev/gsensor)
#
# Compilacion NATIVA en la placa (como en HelloModule3 del Lab2):
#   make            -> genera gsensor.ko
#   make clean
#
# Requiere los kernel headers en /lib/modules/$(uname -r)/build
# (confirmar que existen en la imagen de la placa).
# =========================================================================
obj-m += gsensor.o
gsensor-objs := gsensor_driver.o adxl345_hw.o

KDIR := /lib/modules/$(shell uname -r)/build

all:
	$(MAKE) -C $(KDIR) M=$(CURDIR) modules

clean:
	$(MAKE) -C $(KDIR) M=$(CURDIR) clean

.PHONY: all clean
