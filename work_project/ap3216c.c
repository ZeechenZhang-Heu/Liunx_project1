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
#include "ap3216c.h"
#include "mpu6050.h"
#include "i2c_generic.h"
#define AP3216C_NAME "ap3216c"
/*读取ap3216c的n个寄存器 */


struct i2c_device_info_t *ap3216c_info;
int ap3216c_reg_init(struct i2c_device_info_t *dev){
    u8 data;
    i2c_generic_write_reg(dev, AP3216C_SYSTEMCONG, 0x4); /*复位*/
    mdelay(50);
    i2c_generic_write_reg(dev, AP3216C_SYSTEMCONG, 0x3); /*开启ALS、PS+IR */
    data = i2c_generic_read_reg(dev, AP3216C_SYSTEMCONG);  /*读取刚刚写入的寄存器的值*/
    printk("data: %x\r\n", data);
    if(data == 0x03){
        printk("ap3216c init success");
        return 0;
    }
	return -1;
}
/*初始化ap3216c*/
int ap3216c_open(struct inode *inode, struct file *filp){
    int res;
    dev_t devid = inode->i_cdev->dev;
    printk("open major %d\r\n", MAJOR(devid));
    filp->private_data = ap3216c_info;
    res = ap3216c_reg_init(ap3216c_info);
    return res;
}
ssize_t ap3216c_read(struct file *filp, char __user *user, size_t size, loff_t *offset){
    u8 buf[6];
    int i;
    int count;
    struct i2c_device_info_t* private = (struct i2c_device_info_t*)filp->private_data;
    if(size >6){
        return -EINVAL;
    }
    for(i = 0; i < 6; i++){
        buf[i] = i2c_generic_read_reg(private, AP3216C_IRDATALOW + i);
    }
    count = copy_to_user(user, buf, size);
    
    return count;
}

ssize_t ap3216c_write(struct file *filp, const char __user *user, size_t size, loff_t *offset){
    // struct i2c_device_info_t* private = (struct i2c_device_info_t*)filp->private_data;
    printk("kernel write\r\n");
    return 0;

}
#define AP3216C_MAGIC 'M'
#define AP3216C_ACCELERATE_ENABLE _IO(AP3216C_MAGIC, 10)
#define AP3216C_ACCELERATE_DISABLE _IO(AP3216C_MAGIC, 11)
#define AP3216C_GACCELERATE_ENABLE _IO(AP3216C_MAGIC, 12)
#define AP3216C_GACCELERATE_DISABLE _IO(AP3216C_MAGIC, 13)
#define AP3216C_TEMPU_ENABLE _IO(AP3216C_MAGIC, 14)
#define AP3216C_TEMPU_DISABLE _IO(AP3216C_MAGIC, 15)

long ap3216c_ioctl(struct file *filp, unsigned int cmd, unsigned long arg){
    // int val;
    // struct i2c_device_info_t* private = (struct i2c_device_info_t*)filp->private_data;
    switch(cmd){
    // case AP3216C_ACCELERATE_ENABLE:
    //     val = i2c_generic_read_reg(private, MPU_PWR_MGMT2_REG);
    //     if(val < 0) return val;
    //     val &= ~0x38;
    //     val = i2c_generic_write_reg(private, MPU_PWR_MGMT2_REG, val);
    //     if(val < 0) return val;
    //     break;
    // case AP3216C_ACCELERATE_DISABLE:
    //     printk("disable ACCELERATE\r\n");
    //     val = i2c_generic_read_reg(private, MPU_PWR_MGMT2_REG);
    //     if(val < 0) val;
    //     val |= 0x38;
    //     val = i2c_generic_write_reg(private, MPU_PWR_MGMT2_REG, val);
    //     if(val < 0) return val;
    //     break;
    // case AP3216C_GACCELERATE_ENABLE:
    //     // 启用陀螺仪
    //     val = i2c_generic_read_reg(private, MPU_PWR_MGMT2_REG);
    //     if (val < 0) return val;
    //     val &= ~0x07; // 清除陀螺仪的禁用位
    //     val = i2c_generic_write_reg(private, MPU_PWR_MGMT2_REG, val);
    //     if (val < 0) return val;
    //     break;

    // case AP3216C_GACCELERATE_DISABLE:
    //     // 禁用陀螺仪
    //     val = i2c_generic_read_reg(private, MPU_PWR_MGMT2_REG);
    //     if (val < 0) return val;
    //     val |= 0x07; // 设置陀螺仪的禁用位
    //     val = i2c_generic_write_reg(private, MPU_PWR_MGMT2_REG, val);
    //     if (val < 0) return val;
    //     break;

    // case AP3216C_TEMPU_ENABLE:
    //     // 启用温度传感器
    //     val = i2c_generic_read_reg(private, MPU_PWR_MGMT1_REG);
    //     if (val < 0) return val;
    //     val &= ~0x08; // 清除温度传感器的禁用位
    //     val = i2c_generic_write_reg(private, MPU_PWR_MGMT1_REG, val);
    //     if (val < 0) return val;
    //     break;

    // case AP3216C_TEMPU_DISABLE:
    //     // 禁用温度传感器
    //     printk("disable tempu\r\n");
    //     val = i2c_generic_read_reg(private, MPU_PWR_MGMT1_REG);
    //     if (val < 0) return val;
    //     val |= 0x08; // 设置温度传感器的禁用位
    //     val = i2c_generic_write_reg(private, MPU_PWR_MGMT1_REG, val);
    //     if (val < 0) return val;
    //     break;

    // default:
        return -ENOTTY;
    }
    return 0;
}

int ap3216c_release(struct inode *innode, struct file *filp){
    printk("kernel close\r\n");
    return 0;
}
static const struct file_operations ops = {
    .owner = THIS_MODULE,
    .open = ap3216c_open,
    .read = ap3216c_read,
    .write = ap3216c_write,
    .release = ap3216c_release,
    .unlocked_ioctl = ap3216c_ioctl,
};
static int ap3216c_probe(struct i2c_client *i2c_client, const struct i2c_device_id *id){
    int ret;
    printk("probe\r\n");
    /*搭建字符设备驱动框架*/
    ap3216c_info = devm_kzalloc(&i2c_client->dev, sizeof(struct i2c_device_info_t), GFP_KERNEL);
    if(mpu6050_info != NULL){
        if(mpu6050_info->major > 0){
            printk("mpu6050 %d\r\n", mpu6050_info->major);
            ap3216c_info->major = mpu6050_info->major;
        }
    }
    if(ap3216c_info->major > 0){
        ap3216c_info->devid = MKDEV(ap3216c_info->major, mpu6050_info->minor+1);
        ret = register_chrdev_region(ap3216c_info->devid, 1, AP3216C_NAME);
    }else{
        ret = alloc_chrdev_region(&ap3216c_info->devid, 0, 1, AP3216C_NAME);
    }
    ap3216c_info->major = MAJOR(ap3216c_info->devid);
    ap3216c_info->minor = MINOR(ap3216c_info->devid);
    if(ret < 0 ){
        printk("i2c info chrdev region err\r\n");
        goto fail_devid;
    }
    printk("i2c info major: [%d] minor: [%d]\r\n", ap3216c_info->major, ap3216c_info->minor);
    ap3216c_info->cdev.owner = THIS_MODULE;
    cdev_init(&(ap3216c_info->cdev), &ops);
    ret = cdev_add(&(ap3216c_info->cdev), ap3216c_info->devid, 1);
    if(ret < 0){
        printk("cdev error");
        goto fail_cdev;
    }
    ap3216c_info->class = class_create(THIS_MODULE, AP3216C_NAME);
    if(IS_ERR(ap3216c_info->class)){
        ret = PTR_ERR(ap3216c_info->class);
        printk("create class failed");
        goto fail_class;
    }
    ap3216c_info->device = device_create(ap3216c_info->class, NULL, ap3216c_info->devid, NULL, AP3216C_NAME);
    if(IS_ERR(ap3216c_info->device)){
        ret = PTR_ERR(ap3216c_info->device);
        goto fail_device;
    }
    ap3216c_info->private_data = i2c_client;
    return ret;
fail_device:
    class_destroy(ap3216c_info->class);
fail_class:
    cdev_del(&ap3216c_info->cdev);
fail_cdev:
    unregister_chrdev(ap3216c_info->major, AP3216C_NAME);
fail_devid:
    return ret;
}
static int ap3216c_remove(struct i2c_client *i2c){

    return 0;
}
static struct i2c_device_id ap3216c_id[] = {
    {"zewu,ap3216c", 0},
    {}
};
struct of_device_id ap3216c_of_id[] = {
    {.compatible = "zewu,ap3216c"},
    {}
};
static struct i2c_driver ap3216c_driver = {
    .probe = ap3216c_probe,
    .remove = ap3216c_remove,
    .driver = {
        .name = "ap3216c",
        .owner = THIS_MODULE,
        .of_match_table = of_match_ptr(ap3216c_of_id),
    },
    .id_table = ap3216c_id
};
static int ap3216c_init(void){
    i2c_add_driver(&ap3216c_driver);
    return 0;
}

static void __exit ap3216c_exit(void)
{
    if (ap3216c_info->device) {
        device_destroy(ap3216c_info->class, ap3216c_info->devid);
        ap3216c_info->device = NULL;  // 清空指针
    }
   // 检查class是否有效
    if (ap3216c_info->class) {
        class_destroy(ap3216c_info->class);
        ap3216c_info->class = NULL;  // 清空指针
    }
    
    // 删除字符设备
    cdev_del(&(ap3216c_info->cdev));
    
    // 注销设备号
    unregister_chrdev_region(ap3216c_info->devid, 1);
    i2c_del_driver(&ap3216c_driver);
}
EXPORT_SYMBOL(ap3216c_info);
module_init(ap3216c_init);
module_exit(ap3216c_exit);
MODULE_LICENSE("GPL");



