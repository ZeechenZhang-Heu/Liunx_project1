#include "stdio.h"
#include "unistd.h"
#include <stdint.h>
#include "sys/types.h"
#include "sys/stat.h"
#include "sys/ioctl.h"
#include "fcntl.h"
#include "stdlib.h"
#include "string.h"
#include <poll.h>
#include <sys/select.h>
#include <sys/time.h>
#include <signal.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#define MPU6050_MAGIC 'M'
#define MPU6050_ACCELERATE_ENABLE _IO(MPU6050_MAGIC, 10)
#define MPU6050_ACCELERATE_DISABLE _IO(MPU6050_MAGIC, 11)
#define MPU6050_GACCELERATE_ENABLE _IO(MPU6050_MAGIC, 12)
#define MPU6050_GACCELERATE_DISABLE _IO(MPU6050_MAGIC, 13)
#define MPU6050_TEMPU_ENABLE _IO(MPU6050_MAGIC, 14)
#define MPU6050_TEMPU_DISABLE _IO(MPU6050_MAGIC, 15)
int main(int argc, char *argv[])
{
	int fd;
	char *filename;
	uint8_t databuf[14];
	unsigned short ir, als, ps;
	int ret = 0;

	if (argc != 2) {
		printf("Error Usage!\r\n");
		return -1;
	}

	filename = argv[1];
	fd = open(filename, O_RDWR);
	if(fd < 0) {
		printf("can't open file %s\r\n", filename);
		return -1;
	}
	ioctl(fd, MPU6050_TEMPU_DISABLE);
	while (1) {
		ret = read(fd, databuf, 14);
		printf("ax = %f \n", (int16_t)((databuf[0] << 8) | databuf[1])/16384.0f);
		printf("ay = %f \n", (int16_t)((databuf[2] << 8) | databuf[3])/16384.0f);
		printf("az = %f \n", (int16_t)((databuf[4] << 8) | databuf[5])/16384.0f);
		printf("temp = %f \n", (int16_t)((databuf[6] << 8) | databuf[7])/340 + 36.53f);
		printf("gz = %f \n", (int16_t)((databuf[8] << 8) | databuf[9])/131.0f);
		printf("gz = %f \n", (int16_t)((databuf[10] << 8) | databuf[11])/131.0f);
		printf("gz = %f \n", (int16_t)((databuf[12] << 8) | databuf[13])/131.0f);

		usleep(200000); /*100ms */
	}
	close(fd);	/* 关闭文件 */	
	return 0;
}

