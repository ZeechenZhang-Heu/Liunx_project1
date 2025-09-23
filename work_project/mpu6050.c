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
#include <linux/ioctl.h>
#include "mpu6050.h"
#include "i2c_generic.h"
#define MPU6050_NAME "mpu6050"
/*读取mpu6050的n个寄存器 */

/* 写入mpu6050的寄存器 */
// struct i2c_device_info_t{
//     const char* name;
//     int major;
//     int minio;
//     dev_t devid;
//     struct cdev cdev;
//     struct class* class;
//     struct device* device;
//     void *private_data;
// };
struct i2c_device_info_t * mpu6050_info;
// static struct i2c_device_info_t mpu6050_info = {
//     .major = 0,
//     .minio = 0
// };
// static struct i2c_device_info_t* ap3216c_info;
#define USE_I2C_TRANSFER
//指定地址读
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
//指定地址写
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
/*读取寄存器需要先发送寄存器的地址，然后再读取 */
void mpu6050_reg_init(struct i2c_device_info_t *dev){
    u8 data;
    // i2c_generic_write_reg(dev, 0x6B, 0x00); /*复位*/
    // mdelay(50);
    // i2c_generic_write_reg(dev, MPU6050_SYSTEMCONG, 0x3); /*开启ALS、PS+IR */
    // data = i2c_generic_read_reg(dev, MPU6050_SYSTEMCONG);  /*读取刚刚写入的寄存器的值*/
    // printk("data: %x\r\n", data);
    i2c_generic_write_reg(dev, MPU_PWR_MGMT1_REG, 0x80);
    mdelay(100);
    i2c_generic_write_reg(dev, MPU_PWR_MGMT1_REG, 0X00);
    i2c_generic_write_reg(dev, MPU_GYRO_CFG_REG, 3<<3);/*陀螺仪传感器,±2000dps*/
    i2c_generic_write_reg(dev, MPU_ACCEL_CFG_REG, 0<<3);/*加速度传感器,±2g*/
    i2c_generic_write_reg(dev, MPU_SAMPLE_RATE_REG, 1000 /50-1);/*设置采样率50Hz*/
    i2c_generic_write_reg(dev, MPU_CFG_REG, 4);/*自动设置LPF为采样率的一半*/
	i2c_generic_write_reg(dev, MPU_INT_EN_REG, 0X00);/*关闭所有中断*/
	i2c_generic_write_reg(dev, MPU_USER_CTRL_REG, 0X00);/*I2C主模式关闭*/
	i2c_generic_write_reg(dev, MPU_FIFO_EN_REG, 0X00);/*关闭FIFO*/
	i2c_generic_write_reg(dev, MPU_INTBP_CFG_REG, 0X80);/*INT引脚低电平有效*/
    data = i2c_generic_read_reg(dev, MPU_DEVICE_ID_REG);
    if(data == MPU_ADDR){
        printk("mpu6050 is exits ! \n");
        i2c_generic_write_reg(dev, MPU_PWR_MGMT1_REG, 0X01);	/*设置CLKSEL,PLL X轴为参考*/
		i2c_generic_write_reg(dev, MPU_PWR_MGMT2_REG, 0X00);	/*加速度与陀螺仪都工作*/
		return;
    }
    printk("failed !I2C ID is error ! \n");
	return; 
}
/*初始化mpu6050*/
int mpu6050_open(struct inode *inode, struct file *filp){
    dev_t devid = inode->i_cdev->dev;
    printk("open major %d\r\n", MAJOR(devid));
    filp->private_data = mpu6050_info;
    mpu6050_reg_init(mpu6050_info);

    return 0;
}
ssize_t mpu6050_read(struct file *filp, char __user *user, size_t size, loff_t *offset){
    int ret;
    int count;
    u8 rxbuf[14];
    struct i2c_device_info_t* private = (struct i2c_device_info_t*)filp->private_data;
    if(size > 14){
        return -EINVAL;
    }
    ret = i2c_generic_read_regs(private, MPU_ACCEL_XOUTH_REG, rxbuf, 14);
    count = copy_to_user(user, rxbuf, size);
    // ret = i2c_generic_read_regs();
    return count;
}

ssize_t mpu6050_write(struct file *filp, const char __user *user, size_t size, loff_t *offset){
    // int count;
    // struct i2c_device_info_t* private = (struct i2c_device_info_t*)filp->private_data;
    printk("kernel write\r\n");
    return 0;

}
#define MPU6050_MAGIC 'M'
#define MPU6050_ACCELERATE_ENABLE _IO(MPU6050_MAGIC, 10)
#define MPU6050_ACCELERATE_DISABLE _IO(MPU6050_MAGIC, 11)
#define MPU6050_GACCELERATE_ENABLE _IO(MPU6050_MAGIC, 12)
#define MPU6050_GACCELERATE_DISABLE _IO(MPU6050_MAGIC, 13)
#define MPU6050_TEMPU_ENABLE _IO(MPU6050_MAGIC, 14)
#define MPU6050_TEMPU_DISABLE _IO(MPU6050_MAGIC, 15)
#define MPU6050_MOTION_THR _IOW(MPU6050_MAGIC, 16, u8) // 运动阈值寄存器
#define MPU6050_MOTION_DUR _IOW(MPU6050_MAGIC, 17, u8) // 持续时间寄存器
#define MPU6050_MOT_DETECT_CTRL _IO(MPU6050_MAGIC, 18)

long mpu6050_ioctl(struct file *filp, unsigned int cmd, unsigned long arg){
    int val;
    struct i2c_device_info_t* private = (struct i2c_device_info_t*)filp->private_data;
    switch(cmd){
    case MPU6050_ACCELERATE_ENABLE:
        val = i2c_generic_read_reg(private, MPU_PWR_MGMT2_REG);
        if(val < 0) return val;
        val &= ~0x38;
        val = i2c_generic_write_reg(private, MPU_PWR_MGMT2_REG, val);
        if(val < 0) return val;
        break;
    case MPU6050_ACCELERATE_DISABLE:
        printk("disable ACCELERATE\r\n");
        val = i2c_generic_read_reg(private, MPU_PWR_MGMT2_REG);
        if(val < 0) return val;
        val |= 0x38;
        val = i2c_generic_write_reg(private, MPU_PWR_MGMT2_REG, val);
        if(val < 0) return val;
        break;
    case MPU6050_GACCELERATE_ENABLE:
        // 启用陀螺仪
        val = i2c_generic_read_reg(private, MPU_PWR_MGMT2_REG);
        if (val < 0) return val;
        val &= ~0x07; // 清除陀螺仪的禁用位
        val = i2c_generic_write_reg(private, MPU_PWR_MGMT2_REG, val);
        if (val < 0) return val;
        break;

    case MPU6050_GACCELERATE_DISABLE:
        // 禁用陀螺仪
        val = i2c_generic_read_reg(private, MPU_PWR_MGMT2_REG);
        if (val < 0) return val;
        val |= 0x07; // 设置陀螺仪的禁用位
        val = i2c_generic_write_reg(private, MPU_PWR_MGMT2_REG, val);
        if (val < 0) return val;
        break;

    case MPU6050_TEMPU_ENABLE:
        // 启用温度传感器
        val = i2c_generic_read_reg(private, MPU_PWR_MGMT1_REG);
        if (val < 0) return val;
        val &= ~0x08; // 清除温度传感器的禁用位
        val = i2c_generic_write_reg(private, MPU_PWR_MGMT1_REG, val);
        if (val < 0) return val;
        break;

    case MPU6050_TEMPU_DISABLE:
        // 禁用温度传感器
        printk("disable tempu\r\n");
        val = i2c_generic_read_reg(private, MPU_PWR_MGMT1_REG);
        if (val < 0) return val;
        val |= 0x08; // 设置温度传感器的禁用位
        val = i2c_generic_write_reg(private, MPU_PWR_MGMT1_REG, val);
        if (val < 0) return val;
        break;
    case MPU6050_MOTION_THR:
        printk("motion thr %d\r\n", (u8)arg);
        val = i2c_generic_write_reg(private, MPU_MOTION_DET_REG, (u8)arg);
        break;
    case MPU6050_MOTION_DUR:
        printk("motion dur %d\r\n", (u8)arg);
        val = i2c_generic_write_reg(private, MPU_MOTION_DET_REG, (u8)arg);
        break;
    case MPU6050_MOT_DETECT_CTRL:
        val = i2c_generic_write_reg(private, MPU_MOTION_DET_REG, 0x15); // 示例值
        break;
    default:
        return -ENOTTY;
    }
    return 0;
}

int mpu6050_release(struct inode *innode, struct file *filp){
    printk("kernel close\r\n");
    return 0;
}
static const struct file_operations ops = {
    .owner = THIS_MODULE,
    .open = mpu6050_open,
    .read = mpu6050_read,
    .write = mpu6050_write,
    .release = mpu6050_release,
    .unlocked_ioctl = mpu6050_ioctl,
};

static int mpu6050_probe(struct i2c_client *i2c_client, const struct i2c_device_id *id){
    int ret;
    printk("probe\r\n");
    printk("%s\r\n", i2c_client->name);
    mpu6050_info = devm_kzalloc(&i2c_client->dev, sizeof(struct i2c_device_info_t), GFP_KERNEL);
    if(mpu6050_info->major > 0){
    mpu6050_info->devid = MKDEV(mpu6050_info->major, 0);
        ret = register_chrdev_region(mpu6050_info->devid, 1, MPU6050_NAME);
    }else{
        ret = alloc_chrdev_region(&mpu6050_info->devid, 0, 1, MPU6050_NAME);
    }
    mpu6050_info->major = MAJOR(mpu6050_info->devid);
    mpu6050_info->minor = MINOR(mpu6050_info->devid);
    if(ret < 0 ){
        printk("i2c info chrdev region err\r\n");
        goto fail_devid;
    }
    printk("i2c info major: [%d] minor: [%d]\r\n", mpu6050_info->major, mpu6050_info->minor);
    mpu6050_info->cdev.owner = THIS_MODULE;
    cdev_init(&mpu6050_info->cdev, &ops);
    ret = cdev_add(&mpu6050_info->cdev, mpu6050_info->devid, 1);
    if(ret < 0){
        printk("cdev error");
        goto fail_cdev;
    }
    mpu6050_info->class = class_create(THIS_MODULE, MPU6050_NAME);
    if(IS_ERR(mpu6050_info->class)){
        ret = PTR_ERR(mpu6050_info->class);
        printk("create class failed");
        goto fail_class;
    }
    mpu6050_info->device = device_create(mpu6050_info->class, NULL, mpu6050_info->devid, NULL, MPU6050_NAME);
    if(IS_ERR(mpu6050_info->device)){
        ret = PTR_ERR(mpu6050_info->device);
        goto fail_device;
    }
    mpu6050_info->private_data = i2c_client;
    return ret;
fail_device:
    class_destroy(mpu6050_info->class);
fail_class:
    cdev_del(&mpu6050_info->cdev);
fail_cdev:
    unregister_chrdev(mpu6050_info->major, MPU6050_NAME);
fail_devid:
    return ret;

    
}
static int mpu6050_remove(struct i2c_client *i2c){

    return 0;
}
static struct i2c_device_id mpu6050_id[] = {
    {"zewu,mpu6050", 0},
    {}
};
struct of_device_id mpu6050_of_id[] = {
    {.compatible = "zewu,mpu6050"},
    {}
};
static struct i2c_driver mpu6050_driver = {
    .probe = mpu6050_probe,
    .remove = mpu6050_remove,
    .driver = {
        .name = "mpu6050",
        .owner = THIS_MODULE,
        .of_match_table = of_match_ptr(mpu6050_of_id),
    },
    .id_table = mpu6050_id
};
static int mpu6050_init(void){
    i2c_add_driver(&mpu6050_driver);
    return 0;
}

static void __exit mpu6050_exit(void)
{
    if (mpu6050_info->device) {
        device_destroy(mpu6050_info->class, mpu6050_info->devid);
        mpu6050_info->device = NULL;  // 清空指针
            }
        // 检查class是否有效
    if (mpu6050_info->class) {
        class_destroy(mpu6050_info->class);
        mpu6050_info->class = NULL;  // 清空指针
    }
            // 删除字符设备
    cdev_del(&mpu6050_info->cdev);
            
            // 注销设备号
    unregister_chrdev_region(mpu6050_info->devid, 1);
    i2c_del_driver(&mpu6050_driver);
    

}

EXPORT_SYMBOL(mpu6050_info);

module_init(mpu6050_init);
module_exit(mpu6050_exit);
MODULE_LICENSE("GPL");



