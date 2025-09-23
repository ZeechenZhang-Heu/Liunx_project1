
obj-m += work.o
obj-m += mpu6050.o
obj-m += ap3216c.o
obj-m += am2320.o
obj-m += misc_led_beep.o
obj-m += dh11.o

KDIR =/home/book/linux-imx-rel_imx_4.1.15_2.1.0_ga
all:
	make -C $(KDIR) M=$(PWD) modules
	$(CROSS_COMPILE)gcc -o app_mpu6050 app_mpu6050.c
	$(CROSS_COMPILE)gcc -o app_ap3216c app_ap3216c.c
	$(CROSS_COMPILE)gcc -o app_am2320 app_am2320.c
clean:
	make -C $(KDIR) M=$(PWD) modules clean
	rm -rf modules.order

	