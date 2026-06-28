/* =========================================================================
 * gsensor_driver.c - Character device driver /dev/gsensor (ADXL345)
 *
 * Modulo de kernel que da acceso por fichero al acelerometro. Sigue el
 * esquema de la Figura 1 de embed_lab7 (Lab2 Part II) y la plantilla de
 * char-driver de HelloModule3.
 *
 * Una lectura de /dev/gsensor devuelve una linea con el formato:
 *      R XXXX YYYY ZZZZ SS
 *   R    = 1 si el dato es nuevo, 0 si es repetido
 *   XYZ  = aceleracion (con signo) en cada eje
 *   SS   = factor de escala en mg/LSB
 *
 * La parte que toca el I2C0 esta en adxl345_hw.c (de momento en STUB).
 * ========================================================================= */
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/uaccess.h>
#include <linux/io.h>

#include "adxl345_hw.h"

#define DEVICE_NAME  "gsensor"
#define BUF_LEN      64

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Kevin Arancibia Calderón");
MODULE_DESCRIPTION("Driver de caracteres para el acelerometro ADXL345 (DE10-Standard)");

/* Punteros virtuales compartidos con adxl345_hw.c */
volatile int *I2C0_ptr   = NULL;
volatile int *SYSMGR_ptr = NULL;

/* Estructuras del char device */
static dev_t          dev_no   = 0;
static struct cdev   *gs_cdev  = NULL;
static struct class  *gs_class = NULL;

/* ----------------------------------------------------------------- fops */
static int gs_open(struct inode *inode, struct file *filp)
{
    (void)inode; (void)filp;
    return 0;
}

static int gs_release(struct inode *inode, struct file *filp)
{
    (void)inode; (void)filp;
    return 0;
}

static ssize_t gs_read(struct file *filp, char __user *buffer,
                       size_t length, loff_t *offset)
{
    char msg[BUF_LEN];
    int  len;
    s16  xyz[3];
    int  nuevo, escala;

    (void)filp;

    /* Patron de los labs de Intel (embed_lab3/7): tras entregar la linea,
     * la siguiente llamada devuelve 0 (EOF) Y reinicia el offset, de modo
     * que la lectura posterior regenera datos nuevos. Asi 'cat' termina
     * limpiamente y una app puede leer en bucle SIN necesitar lseek()
     * (lseek falla con -ESPIPE en char devices sin .llseek). */
    if (*offset > 0) {
        *offset = 0;
        return 0;
    }

    nuevo  = ADXL345_IsDataReady();
    ADXL345_XYZ_Read(xyz);
    escala = ADXL345_Scale();

    len = snprintf(msg, BUF_LEN, "%d %d %d %d %d\n",
                   nuevo, xyz[0], xyz[1], xyz[2], escala);

    if (len > (int)length)
        len = (int)length;

    if (copy_to_user(buffer, msg, len) != 0)
        return -EFAULT;

    *offset += len;
    return len;
}

static struct file_operations gs_fops = {
    .owner   = THIS_MODULE,
    .open    = gs_open,
    .release = gs_release,
    .read    = gs_read,
};

/* ---------------------------------------------------------------- init */
static int __init gsensor_start(void)
{
    int err;

    /* 1. Crear el dispositivo de caracteres /dev/gsensor */
    if ((err = alloc_chrdev_region(&dev_no, 0, 1, DEVICE_NAME)) < 0) {
        printk(KERN_ERR "[gsensor] alloc_chrdev_region fallo\n");
        return err;
    }
    /* NOTA: class_create(THIS_MODULE, name) es la firma de kernels < 6.4
     * (las imagenes DE10 usan 3.x/4.x). En kernels >= 6.4 seria
     * class_create(name) a secas. */
    gs_class = class_create(THIS_MODULE, DEVICE_NAME);
    if (IS_ERR(gs_class)) {
        unregister_chrdev_region(dev_no, 1);
        return PTR_ERR(gs_class);
    }
    gs_cdev = cdev_alloc();
    gs_cdev->ops   = &gs_fops;
    gs_cdev->owner = THIS_MODULE;
    if ((err = cdev_add(gs_cdev, dev_no, 1)) < 0) {
        printk(KERN_ERR "[gsensor] cdev_add fallo\n");
        cdev_del(gs_cdev);
        class_destroy(gs_class);
        unregister_chrdev_region(dev_no, 1);
        return err;
    }
    device_create(gs_class, NULL, dev_no, NULL, DEVICE_NAME);

    /* 2. Mapear los registros del HPS (I2C0 y System Manager) */
    I2C0_ptr   = (volatile int *)ioremap(0xFFC04000, 0x00000100);
    SYSMGR_ptr = (volatile int *)ioremap(0xFFD08000, 0x00000800);
    if (!I2C0_ptr || !SYSMGR_ptr) {
        /* Sin mapeo no se puede tocar el bus: fallar el insmod en vez de
         * dejar punteros NULL que provocarian un oops en la primera lectura. */
        printk(KERN_ERR "[gsensor] ioremap fallo\n");
        if (I2C0_ptr)   iounmap((void *)I2C0_ptr);
        if (SYSMGR_ptr) iounmap((void *)SYSMGR_ptr);
        device_destroy(gs_class, dev_no);
        cdev_del(gs_cdev);
        class_destroy(gs_class);
        unregister_chrdev_region(dev_no, 1);
        return -ENOMEM;
    }

    /* 3. Inicializar pinmux, controlador I2C0 y el ADXL345 */
    Pinmux_Config();
    I2C0_Init();

    /* Diagnostico: comprobar que el ADXL345 responde (DEVID debe ser 0xE5).
     * Si falla aqui, mirar 'dmesg': lo mas probable es que el driver i2c del
     * kernel posea el I2C0 (ver docs/PENDIENTE.md -> unbind). */
    {
        u8 id = 0;
        ADXL345_IdRead(&id);
        if (id != 0xE5)
            printk(KERN_ERR "[gsensor] DEVID=0x%02X (esperado 0xE5): "
                            "el ADXL345 no responde\n", id);
        else
            printk(KERN_INFO "[gsensor] ADXL345 detectado (DEVID=0xE5)\n");
    }

    ADXL345_Init();

    printk(KERN_INFO "[gsensor] cargado. /dev/%s listo.\n", DEVICE_NAME);
    return 0;
}

/* ---------------------------------------------------------------- exit */
static void __exit gsensor_stop(void)
{
    if (I2C0_ptr)   iounmap((void *)I2C0_ptr);
    if (SYSMGR_ptr) iounmap((void *)SYSMGR_ptr);

    device_destroy(gs_class, dev_no);
    cdev_del(gs_cdev);
    class_destroy(gs_class);
    unregister_chrdev_region(dev_no, 1);

    printk(KERN_INFO "[gsensor] descargado.\n");
}

module_init(gsensor_start);
module_exit(gsensor_stop);
