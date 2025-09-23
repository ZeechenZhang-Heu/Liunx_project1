#include <stdio.h>
#include <stdint.h>
#include <termios.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include "app_utils.h"
#include "app_uart.h"
int main(int argc, char **argv){
    uint8_t buf[] = "hello";
    uint8_t rxbuf[1024]; 
    uint8_t rx = 0;
    uint8_t res;
    exec_init();
    exec_shell();
    
    res = app_uart_open("/dev/ttymxc2", O_RDWR | O_NOCTTY | O_NDELAY, "uart_test");
    if(res < 0)return -1;
    app_uart_write("uart_test", buf, 5);
    app_uart_async_read_init("uart_test", NULL);
    int length = app_uart_read("uart_test", &rx, 1);
    if(length > 0){
        APP_LOG_INFO("%x", rx);
    }
    // while (1)
    // {
    //     int length = app_uart_read("uart_test", rxbuf, 10);
    //     for(int i=0;i<length;i++){
    //         APP_LOG_INFO("%x", rxbuf[i]);
    //     }
    // }
    take_photos();
    // while(1)
    // {pause();}
    pause();

}