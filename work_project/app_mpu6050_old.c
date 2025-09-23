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
int main(int argc, char ** argv){
    int fd;
    fd = open("/dev/ap3216c", O_RDWR);
    int data;
    if(fd < 0){
        printf("file open failed");
        return -1;
    }
    while(1){
        read(fd, &data, sizeof(data));
		usleep(200000); /*100ms */
    }
    close(fd);


}

