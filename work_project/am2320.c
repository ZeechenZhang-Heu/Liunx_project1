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
#include "am2320.h"
#include "ap3216c.h"
#include "i2c_generic.h"
#define AM2320_NAME "am2320"//温湿度传感器

struct i2c_device_info_t* am2320_info;
int  am2320_reg_init(struct i2c_device_info_t *dev){
    u8 data;
    int ret;
    struct i2c_client *i2c_client = (struct i2c_client *)dev->private_data;
    data = 0x00;
    printk("%s\r\n", i2c_client->name);
    ret = i2c_master_send(i2c_client, &data, 1);
    if(ret < 0){
        printk("open err %d", ret);
        return ret;
    }
    mdelay(2);
	return 0; 
}
/*初始化am2320*/
int am2320_open(struct inode *inode, struct file *filp){
    dev_t devid = inode->i_cdev->dev;
    printk("open major %d\r\n", MAJOR(devid));
    filp->private_data = am2320_info;
    // am2320_reg_init(am2320_info);

    return 0;
}
ssize_t am2320_read(struct file *filp, char __user *user, size_t size, loff_t *offset){
    int ret;
    int count;
    u8 rxbuf[8];
    u8 command[3];
    int i;
        struct i2c_msg msg[2];
    struct i2c_device_info_t* private = (struct i2c_device_info_t*)filp->private_data;
    struct i2c_client *i2c_client = (struct i2c_client *)private->private_data;
    // printk("%s\r\n", i2c_client->name);
    if(size > 8){
        return -EINVAL;
    }
    command[0] = 0x03; 
    command[1] = 0x00; 
    command[2] = 0x04; 
    do{
        ret = i2c_master_send(i2c_client, command, 3);

    }while(ret < 0);
    msleep(20);
    i2c_master_recv(i2c_client, rxbuf, 8);
    // printk("%d\r\n",(rxbuf[3]|rxbuf[2]<<8)); // 
    // printk("%d\r\n",(rxbuf[5]|rxbuf[4]<<8)); //
    count = copy_to_user(user, &rxbuf[2], size);
    return count;
}

ssize_t am2320_write(struct file *filp, const char __user *user, size_t size, loff_t *offset){
    // int count;
    // struct i2c_device_info_t* private = (struct i2c_device_info_t*)filp->private_data;
    printk("kernel write\r\n");
    return 0;

}

int am2320_release(struct inode *innode, struct file *filp){
    printk("kernel close\r\n");
    return 0;
}
static const struct file_operations ops = {
    .owner = THIS_MODULE,
    .open = am2320_open,
    .read = am2320_read,
    .write = am2320_write,
    .release = am2320_release,
};

static int am2320_probe(struct i2c_client *i2c_client, const struct i2c_device_id *id){
    int ret;
    printk("probe\r\n");
    printk("%s\r\n", i2c_client->name);
    am2320_info = devm_kzalloc(&i2c_client->dev, sizeof(struct i2c_device_info_t), GFP_KERNEL);
    if(ap3216c_info->major > 0){
        printk("ap3216c major %d\r\n", ap3216c_info->major);
        am2320_info->devid = MKDEV(ap3216c_info->major, ap3216c_info->minor+1);
        ret = register_chrdev_region(am2320_info->devid, 1, AM2320_NAME);
    }else{
        ret = alloc_chrdev_region(&am2320_info->devid, 0, 1, AM2320_NAME);
    }
    am2320_info->major = MAJOR(am2320_info->devid);
    am2320_info->minor = MINOR(am2320_info->devid);
    if(ret < 0 ){
        printk("i2c info chrdev region err\r\n");
        goto fail_devid;
    }
    printk("i2c info major: [%d] minor: [%d]\r\n", am2320_info->major, am2320_info->minor);
    am2320_info->cdev.owner = THIS_MODULE;
    cdev_init(&am2320_info->cdev, &ops);
    ret = cdev_add(&am2320_info->cdev, am2320_info->devid, 1);
    if(ret < 0){
        printk("cdev error");
        goto fail_cdev;
    }
    am2320_info->class = class_create(THIS_MODULE, AM2320_NAME);
    if(IS_ERR(am2320_info->class)){
        ret = PTR_ERR(am2320_info->class);
        printk("create class failed");
        goto fail_class;
    }
    am2320_info->device = device_create(am2320_info->class, NULL, am2320_info->devid, NULL, AM2320_NAME);
    if(IS_ERR(am2320_info->device)){
        ret = PTR_ERR(am2320_info->device);
        goto fail_device;
    }
    am2320_info->private_data = i2c_client;
    return ret;
fail_device:
    class_destroy(am2320_info->class);
fail_class:
    cdev_del(&am2320_info->cdev);
fail_cdev:
    unregister_chrdev(am2320_info->major, AM2320_NAME);
fail_devid:
    return ret;

    
}
static int am2320_remove(struct i2c_client *i2c){

    return 0;
}
static struct i2c_device_id am2320_id[] = {
    {"zewu,am2320", 0},
    {}
};
struct of_device_id am2320_of_id[] = {
    {.compatible = "zewu,am2320"},
    {}
};
MODULE_DEVICE_TABLE(i2c, am2320_id);
MODULE_DEVICE_TABLE(of, am2320_of_id);

static struct i2c_driver am2320_driver = {
    .probe = am2320_probe,
    .remove = am2320_remove,
    .driver = {
        .name = "am2320",
        .owner = THIS_MODULE,
        .of_match_table = of_match_ptr(am2320_of_id),
    },
    .id_table = am2320_id
};
static int am2320_init(void){
    i2c_add_driver(&am2320_driver);
    return 0;
}

static void __exit am2320_exit(void)
{
    if (am2320_info->device) {
        device_destroy(am2320_info->class, am2320_info->devid);
        am2320_info->device = NULL;  // 清空指针
            }
        // 检查class是否有效
    if (am2320_info->class) {
        class_destroy(am2320_info->class);
        am2320_info->class = NULL;  // 清空指针
    }
            // 删除字符设备
    cdev_del(&am2320_info->cdev);
            
            // 注销设备号
    unregister_chrdev_region(am2320_info->devid, 1);
    i2c_del_driver(&am2320_driver);
    

}


module_init(am2320_init);
module_exit(am2320_exit);
MODULE_LICENSE("GPL");



