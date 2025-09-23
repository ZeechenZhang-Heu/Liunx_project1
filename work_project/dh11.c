#include <linux/init.h>
#include <linux/module.h>
#include <linux/miscdevice.h>
#include <linux/fs.h>
#include <asm/gpio.h>
#include <linux/of_gpio.h>
#include <linux/of_irq.h>
#include <linux/pwm.h>
#include <linux/platform_device.h>
#include <linux/delay.h>
#include <linux/uaccess.h>
 struct dh11_info_t
{
    char *name;
    struct device_node *nd;
    int gpio;
};
struct dh11_info_t *dh11_info;
int dh11_open(struct inode * inode, struct file * file)
{

	return 0;
}
int dh11_release(struct inode * inode, struct file *file)
{
	return 0;
}
ssize_t dh11_read(struct file *file, char __user * user_buf, size_t size, loff_t * loff){
    unsigned char dh11data[5] = {0};
    unsigned char val = 0;
    int j=0;
    int i;
    int ret;
    msleep(1000);
    gpio_set_value(dh11_info->gpio, 0);
    msleep(20);
    gpio_set_value(dh11_info->gpio, 1);
    usleep_range(20, 40);
    gpio_direction_input(dh11_info->gpio);
    if(gpio_get_value(dh11_info->gpio) == 0){
        while(gpio_get_value(dh11_info->gpio) == 0);
        while(gpio_get_value(dh11_info->gpio) == 1);
        for(j=0;j<5;j++){
            for(i=0;i<8;i++){
                while(gpio_get_value(dh11_info->gpio) == 0);
                if(gpio_get_value(dh11_info->gpio) == 1){
                    udelay(30);
                    if(gpio_get_value(dh11_info->gpio) == 1){
                        val |= (0x1 << (7 - i));  //数据自高位到低位
				        udelay(40);
                    }else{
                        val &= ~(0x1 << (7 - i));
                    }
                }
            }
            dh11data[j] = val;
        }
    }
    ret = copy_to_user(user_buf, dh11data, 5);
    return ret;
}
static struct file_operations dh11_fops = {
    .owner = THIS_MODULE,
    .open = dh11_open,
    .read = dh11_read,
    .release = dh11_release
};
struct miscdevice misc_dh11 = {
    .minor = MISC_DYNAMIC_MINOR, //动态分配次设备号
    .name = "dh11",             //dev/led1
    .fops = &dh11_fops 
};
int dh11_probe(struct platform_device *dev){
    int ret = 0;
    printk("probe\r\n");
    dh11_info = devm_kzalloc(&dev->dev, sizeof(struct dh11_info_t), GFP_KERNEL);
    if(dh11_info == NULL)return -1;
    misc_register(&misc_dh11);
    dh11_info->nd = of_find_node_by_path("/dh11");
    if(dh11_info->nd == NULL){
            ret = -EINVAL;
            printk("find node error\r\n");
            goto fail_find_node;
    }
    dh11_info->gpio = of_get_named_gpio(dh11_info->nd, "dh11-gpio", 0);
    if(!gpio_is_valid(dh11_info->gpio)){  //判断gpio是否有效
        ret = -EINVAL;
        return -1;
    }
    gpio_request(dh11_info->gpio, "dh11-gpio"); //获取到的名字
    if(ret < 0){
        ret = -EINVAL;
        printk("Cant requeset gpio\r\n");
        return -1;
    }
    ret = gpio_direction_output(dh11_info->gpio, 1);
    if(ret < 0){
        goto fail_set;
    }
    platform_set_drvdata(dev, dh11_info);
    return 0;
fail_set:
    gpio_free(dh11_info->gpio);
fail_find_node:
    misc_deregister(&misc_dh11);
    return ret;
}
int dh11_remove(struct platform_device *dev){
    return 0;
}
const struct of_device_id id_table[] = {
    {.compatible="msic,dh11",.data="dh11"},
    {}
};
struct platform_driver dh11 = {
    .probe = dh11_probe,
    .remove = dh11_remove,
    .driver = {
        .name = "msic,dh11",
        .of_match_table = id_table,
    },
};
static int dh11_init(void){
    platform_driver_register(&dh11);
    return 0;
}
static void dh11_exit(void){
    return;
}
module_init(dh11_init);
module_exit(dh11_exit);
MODULE_LICENSE("GPL");