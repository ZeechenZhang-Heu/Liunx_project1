#include <linux/init.h>
#include <linux/module.h>
#include <linux/i2c.h>
#include <linux/of.h>
#include <linux/kernel.h>
#include <linux/device.h>
#include "linux/kdev_t.h"
#include <linux/printk.h>
#include <linux/cdev.h>
#include <linux/fs.h>
#include <linux/io.h>
#include <linux/err.h>
#include <linux/delay.h>
#include <linux/uaccess.h>
#include <linux/string.h>
#include "i2c_generic.h"
/*读取i2c_generic的n个寄存器 */

struct i2c_device_info_t * i2c_generic_info;

#define USE_I2C_TRANSFER
/*读取寄存器需要先发送寄存器的地址，然后再读取 */
int i2c_generic_read_regs(struct i2c_device_info_t *dev, u8 reg, void *val, int len){
    struct i2c_client *i2c_client = (struct i2c_client *)dev->private_data;
    struct i2c_msg msgs[2];
    int ret;
#ifdef USE_I2C_TRANSFER
    msgs[0].addr = i2c_client->addr;
    msgs[0].flags = 0;
    msgs[0].len = 1;
    msgs[0].buf = &reg;
    msgs[1].addr = i2c_client->addr;
    msgs[1].flags = I2C_M_RD;
    msgs[1].len = len;
    msgs[1].buf = val;
    ret = i2c_transfer(i2c_client->adapter, msgs, 2);
    if (ret < 0) {
        printk("i2c_transfer failed: %d\n", ret);
        return ret;
    }
#else
    ret = i2c_master_send(i2c_client, &reg, 1);
    if (ret < 0) {
        printk("i2c_send failed: %d\n", ret);
    }
    i2c_master_recv(i2c_client, val, len);
#endif
    return 0;
}
int i2c_generic_write_regs(struct i2c_device_info_t *dev, u8 reg, u8 *buf, u8 len) {
    struct i2c_client *i2c_client = (struct i2c_client *)dev->private_data;
    struct i2c_msg msgs;
    int ret;

    u8 b[256];

    // Check if the buffer length exceeds the maximum buffer size
    if (len + 1 > sizeof(b)) {
        printk("Buffer length exceeds maximum buffer size\n");
        return -EINVAL;
    }

    b[0] = reg;
    memcpy(&b[1], buf, len);
#ifdef USE_I2C_TRANSFER
    // Initialize the i2c_msg structure
    msgs.addr = i2c_client->addr;
    msgs.flags = 0;
    msgs.len = len + 1;
    msgs.buf = b;

    printk("msgs addr %x\n", msgs.addr);

    // Perform I2C transfer
    ret = i2c_transfer(i2c_client->adapter, &msgs, 1);
    if (ret < 0) {
        printk("i2c_transfer failed: %d\n", ret);
    }
#else
    ret = i2c_master_send(i2c_client, b, len+1);
    if (ret < 0) {
        printk("i2c_send failed: %d\n", ret);
    }
#endif
    return ret;
}
/*读取i2c_generic一个寄存器*/
u8 i2c_generic_read_reg(struct i2c_device_info_t *dev, u8 reg){
    u8 data = 0;
    i2c_generic_read_regs(dev, reg, &data, 1);
    return data;
}
u8 i2c_generic_write_reg(struct i2c_device_info_t *dev, u8 reg, u8 data){
    int ret;
    ret = i2c_generic_write_regs(dev, reg, &data, 1);
    return ret; 
}
EXPORT_SYMBOL_GPL(i2c_generic_read_reg);
EXPORT_SYMBOL_GPL(i2c_generic_write_reg);
EXPORT_SYMBOL_GPL(i2c_generic_write_regs);
EXPORT_SYMBOL_GPL(i2c_generic_read_regs);

MODULE_LICENSE("GPL");



