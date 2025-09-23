#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <termios.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <signal.h>

typedef  struct{
   uint16_t temp;     /*温度传感器数据 */
   uint16_t hum;    /*湿度数据*/
}am2320_data_t;
am2320_data_t am2320_data;
int main(int argc, char ** argv){
    int fd;
    fd = open("/dev/am2320", O_RDWR);
    uint8_t data[4];
    if(fd < 0){
        printf("file open failed");
        return -1;
    }
    while(1){

        read(fd, data, 4);
        printf("%d\r\n",(data[3]|data[2]<<8)); // 温度
        printf("%d\r\n",(data[5]|data[4]<<8)); // 湿度
    
        usleep(200000); /*100ms */
    }
    close(fd);


}

