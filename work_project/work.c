#include <linux/fs.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/device.h>
#include <linux/mman.h>
#include <linux/init.h>

static int work_init(void){
    return 0;
}

static void work_exit(void){
    return;
}
module_init(work_init);
module_exit(work_exit);
MODULE_LICENSE("GPL");