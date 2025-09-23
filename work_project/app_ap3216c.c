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
   uint16_t ir;     /*红外传感器数据 */
   uint16_t als;    /*光传感器数据*/
   uint16_t ps;      /* 接近传感器数据*/ 
}ap3216c_data_t;
ap3216c_data_t ap3216c_data;
int main(int argc, char ** argv){
    int fd;
    fd = open("/dev/ap3216c", O_RDWR);
    uint8_t data[6];
    if(fd < 0){
        printf("file open failed");
        return -1;
    }
    while(1){
        read(fd, data, 6);

        if(data[0] & 0X80){  /* IR_OF位为1,则数据无效 */
            ap3216c_data.ir = 0;
            ap3216c_data.ps = 0; 
        }else{
            ap3216c_data.ir = (uint16_t)((uint16_t)data[1]<<2 | data[0] &0x03);
            ap3216c_data.ps = (uint16_t)(((uint16_t)data[5] & 0X3F) << 4 | (data[4] & 0X0F)); 
            printf("ps %d\r\n", ap3216c_data.ps);   // 值越大，表示越有物体接近的可能
            printf("ir %d\r\n", ap3216c_data.ir);  // 红外光，值越大，环境中的红外光强度越高
        }
        ap3216c_data.als = (uint16_t)((uint16_t)(data[3] << 8) | data[2]); 
               
        printf("als %d\r\n", ap3216c_data.als);   //值越大表示光强越高。
    
        usleep(200000); /*100ms */
    }
    close(fd);


}

