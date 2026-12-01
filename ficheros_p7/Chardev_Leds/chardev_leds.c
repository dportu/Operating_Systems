#include <linux/module.h>
#include <asm-generic/errno.h>
#include <linux/init.h>
#include <linux/tty.h>      /* For fg_console */
#include <linux/kd.h>       /* For KDSETLED */
#include <linux/vt_kern.h>
#include <linux/version.h> /* For LINUX_VERSION_CODE */

#define ALL_LEDS_ON 0x7
#define ALL_LEDS_OFF 0


MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Chardev_Leds");

/*
 *  Prototypes
 */
int init_module(void);
void cleanup_module(void);
static ssize_t chardev_leds_write(struct file *, const char *, size_t, loff_t *);


static struct file_operations fops = {
    .write = chardev_leds_write,
	/* Poniendo el campo owner a THIS_MODULE se hará un try_module_get antes de
	 * invocar a open y un module_put tras invocar el close, actualizando así de
	 * forma segura el contador de usuarios del módulo
	 */
	.owner = THIS_MODULE
};


struct tty_driver* kbd_driver= NULL;


/* Get driver handler */
struct tty_driver* get_kbd_driver_handler(void)
{
    printk(KERN_INFO "chardev_leds: loading\n");
    printk(KERN_INFO "chardev_leds: fgconsole is %x\n", fg_console);
#if ( LINUX_VERSION_CODE > KERNEL_VERSION(2,6,32) )
    return vc_cons[fg_console].d->port.tty->driver;
#else
    return vc_cons[fg_console].d->vc_tty->driver;
#endif
}

/* Set led state to that specified by mask */
static inline int set_leds(struct tty_driver* handler, unsigned int mask)
{
#if ( LINUX_VERSION_CODE > KERNEL_VERSION(2,6,32) )
    return (handler->ops->ioctl) (vc_cons[fg_console].d->port.tty, KDSETLED,mask);
#else
    return (handler->ops->ioctl) (vc_cons[fg_console].d->vc_tty, NULL, KDSETLED, mask);
#endif
}

static char msg[BUF_LEN];	/* The msg the device will give when asked */
static char *msg_Ptr;		/* This will be initialized every time the
				   device is opened successfully */

static ssize_t chardev_leds_write(struct file *filp, const char *buff, size_t len, loff_t * off)
{
    int bytes_to_write = length;

    /*
     * Actually transfer the data onto the userspace buffer.
     * For this task we use copy_to_user() due to security issues
     */
    char kbuf[16];
    unsigned int leds;

    if( len > sizeof(kbuf) -1) {
        return -EINVAL;
    }

    if (copy_from_user(buffer,kbuf,bytes_to_write)){
        return -EFAULT;
    }
    kbuf[len] = '\0';

    if(sscanf(kbuf, "%u", &num) != 1) {
        return -EINVAL;
    }

    if(num < 0 || num > 7) {
        return -EINVAL;
    }
    
    set_leds(kbd_driver, num);

    return len;
}

static int __init chardev_leds_init(void)
{
    kbd_driver= get_kbd_driver_handler();
    set_leds(kbd_driver,ALL_LEDS_ON);
    return 0;
}

static void __exit chardev_leds_exit(void)
{
    set_leds(kbd_driver,ALL_LEDS_OFF);
}

module_init(chardev_leds_init);
module_exit(chardev_leds_exit);

