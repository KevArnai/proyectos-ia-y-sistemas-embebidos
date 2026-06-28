/* =========================================================================
 * lwbridge.c - Mapeo unico del Lightweight HPS-to-FPGA Bridge
 * ========================================================================= */
#include "lwbridge.h"
#include "config.h"
#include "address_map_arm_DE10.h"

#include <stdio.h>

#if !MODO_SIMULACION
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>

static int   s_fd = -1;
static void *s_base = NULL;   /* base virtual del LW bridge */
#endif

int lwbridge_init(void)
{
#if MODO_SIMULACION
    printf("[lwbridge] MODO SIMULACION: no se mapea hardware real.\n");
    return 0;
#else
    s_fd = open("/dev/mem", O_RDWR | O_SYNC);
    if (s_fd == -1) {
        fprintf(stderr, "[lwbridge] ERROR: no se pudo abrir /dev/mem (usa sudo).\n");
        return -1;
    }

    s_base = mmap(NULL, LW_BRIDGE_SPAN, PROT_READ | PROT_WRITE,
                  MAP_SHARED, s_fd, LW_BRIDGE_BASE);
    if (s_base == MAP_FAILED) {
        fprintf(stderr, "[lwbridge] ERROR: mmap() fallo.\n");
        close(s_fd);
        s_fd = -1;
        s_base = NULL;
        return -1;
    }
    return 0;
#endif
}

void lwbridge_close(void)
{
#if !MODO_SIMULACION
    if (s_base && s_base != MAP_FAILED)
        munmap(s_base, LW_BRIDGE_SPAN);
    if (s_fd != -1)
        close(s_fd);
    s_base = NULL;
    s_fd = -1;
#endif
}

volatile void *lwbridge_ptr(uint32_t offset)
{
#if MODO_SIMULACION
    (void)offset;
    return NULL;
#else
    if (!s_base) return NULL;
    return (volatile void *)((uint8_t *)s_base + offset);
#endif
}
