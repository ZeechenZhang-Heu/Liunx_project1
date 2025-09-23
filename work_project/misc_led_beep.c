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
 struct led_info_t
{
    char *name;
    struct device_node *nd;
    int gpio;
};
 struct beep_info_t
{
    char *name;
    struct device_node *nd;
    int gpio;
};
struct led_info_t *led_info;
struct beep_info_t *beep_info;

#define LED_MAGIC 'L'
#define LED_ENABLE _IO(LED_MAGIC, 10)
#define LED_DISABLE _IO(LED_MAGIC, 11)
#define BEEP_MAGIC 'B'
#define BEEP_ENABLE _IO(BEEP_MAGIC, 10)
#define BEEP_DISABLE _IO(BEEP_MAGIC, 11)
//这块要用原子操作
long led_ioctl(struct file *filp, unsigned int cmd, unsigned long arg){
    switch(cmd){
        case LED_ENABLE:
            gpio_set_value(led_info->gpio, 0);
            break;
        case LED_DISABLE:
            gpio_set_value(led_info->gpio, 1);
            break;
        default:
        return 1;
    }
    return 0;
}
long beep_ioctl(struct file *filp, unsigned int cmd, unsigned long arg){
    switch(cmd){
        case BEEP_ENABLE:
            gpio_set_value(beep_info->gpio, 0);
            break;
        case BEEP_DISABLE:
            gpio_set_value(beep_info->gpio, 1);
            break;
        default:
        return 1;
    }
    return 0;
}
static struct file_operations led_fops = {
    .owner = THIS_MODULE,
    .unlocked_ioctl = led_ioctl
};
static struct file_operations beep_fops = {
    .owner = THIS_MODULE,
    .unlocked_ioctl = beep_ioctl
};
struct miscdevice misc_led = {
    .minor = MISC_DYNAMIC_MINOR, //动态分配次设备号
    .name = "led1",             //dev/led1
    .fops = &led_fops 
};
struct miscdevice misc_beep = {
    .minor = MISC_DYNAMIC_MINOR, //动态分配次设备号
    .name = "beeps",             //dev/beeps
    .fops = &beep_fops
};
const struct of_device_id id_table[] = {
    {.compatible="msic,led1",.data="led"},
    {.compatible="msic,beep1",.data="beep1"},
    {}
};

int led_beep_probe(struct platform_device *dev){
    
    int ret = 0;
    printk("probe %s\r\n", dev->name);
    if(strcmp(dev->name, "beeps") == 0){
        printk("probe %s\r\n", dev->name);
        led_info = (struct led_info_t *)devm_kzalloc(&dev->dev, sizeof(struct led_info_t), GFP_KERNEL);
        if(led_info == NULL)return -1;
        misc_register(&misc_led);
        led_info->nd = of_find_node_by_path("/led1");
        if(led_info->nd == NULL){
            ret = -EINVAL;
            printk("find node error\r\n");
            goto fail_find_node;
        }
        led_info->gpio = of_get_named_gpio(led_info->nd, "led-gpio", 0);
        if(!gpio_is_valid(led_info->gpio)){  //判断gpio是否有效
            ret = -EINVAL;
            return -1;
        }
        gpio_request(led_info->gpio, "led-gpio"); //获取到的名字
        if(ret < 0){
            ret = -EINVAL;
            printk("Cant requeset gpio\r\n");
            return -1;
        }
        ret = gpio_direction_output(led_info->gpio, 1);
        if(ret < 0){
            goto fail_set;
        }
        platform_set_drvdata(dev, led_info);

    }else if(strcmp(dev->name, "beeps") == 0){
        printk("probe %s\r\n", dev->name);
        beep_info = (struct beep_info_t *)devm_kzalloc(&dev->dev, sizeof(struct beep_info_t), GFP_KERNEL);
        misc_register(&misc_beep);
        if(beep_info == NULL)return -1;
        beep_info->nd = of_find_node_by_path("/beeps");
        if(beep_info->nd == NULL){
            ret = -EINVAL;
            printk("find node error\r\n");
            goto fail_find_node;
        }
        beep_info->gpio = of_get_named_gpio(beep_info->nd, "beep-gpio", 0);
        if(!gpio_is_valid(beep_info->gpio)){  //判断gpio是否有效
            ret = -EINVAL;
            return -1;
        }
        gpio_request(beep_info->gpio, "beep-gpio"); //获取到的名字
        if(ret < 0){
            ret = -EINVAL;
            printk("Cant requeset gpio\r\n");
            return -1;
        }
        printk("gpio %d\r\n", beep_info->gpio);
        ret = gpio_direction_output(beep_info->gpio, 1);
        if(ret < 0){
            goto fail_set;
        }
        platform_set_drvdata(dev, beep_info);
    }
    
    // gpio_set_value(led_info->gpio, 1);  //设置高电平
    // mdelay(3000);
    // gpio_set_value(led_info->gpio, 0);  //设置低电平
    return 0;
fail_set:
    if(strcmp(dev->name, "beeps") == 0)
        gpio_free(led_info->gpio);
    else if(strcmp(dev->name, "beeps") == 0){
        gpio_free(beep_info->gpio);
    }
fail_find_node:
    if(strcmp(dev->name, "beeps") == 0)
        misc_deregister(&misc_led);
    else if(strcmp(dev->name, "beeps") == 0){
        misc_deregister(&misc_beep);
    }
    return ret;

}

int led_beep_remove(struct platform_device *dev){
    if(strcmp(dev->name, "beeps") == 0){
        gpio_set_value(led_info->gpio, 1);  //关闭
        misc_deregister(&misc_led);
    }
    else if(strcmp(dev->name, "beeps") == 0){
        gpio_set_value(beep_info->gpio, 1);  //关闭
        misc_deregister(&misc_beep);
    }
    return 0;
}

struct platform_driver led_beep = {
    .probe = led_beep_probe,
    .remove = led_beep_remove,
    .driver = {
        .name = "msic,led1",
        .of_match_table = id_table,
    },

};

static int msic_led_beep_init(void){

    return platform_driver_register(&led_beep);
};

static void msic_led_beep_exit(void){
    platform_driver_unregister(&led_beep);
    return;
}


module_init(msic_led_beep_init);
module_exit(msic_led_beep_exit);
MODULE_LICENSE("GPL");