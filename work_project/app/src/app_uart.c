#include "app_config.h"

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
#include <signal.h>  // 添加这一行
#include "app_utils.h"
#include "app_uart.h"
#define UART_NR 3
#define UART_NAME "/dev/ttymxc"

struct app_uart_info_t{
    const char *name;
    const char *dev;
    uint8_t used;
    uint32_t fd;
    uart_async_cb cb;
};
struct app_uart_info_t *app_uart_info_arry[UART_NR];
static inline int find_app_uart_info_empty(){
    for (int i = 0; i < UART_NR; i++) {
        if (app_uart_info_arry[i] == NULL || app_uart_info_arry[i]->used == 0) {
            return i;
        }
    }
    return -1; // 没有找到未使用的UART接口
}
static inline int find_app_uart_info_by_name(const char *name){
    if (name == NULL) {
            return -1; // 无效参数
    }
    for (int i = 0; i < UART_NR; i++) {
        if (app_uart_info_arry[i] != NULL && app_uart_info_arry[i]->used == 1 && strcmp(app_uart_info_arry[i]->name, name) == 0) {
            return i;
        }
    }
    return -1; // 没有找到匹配的UART接口
}
int app_uart_open(const char *dev, int flag, const char *name){
    int res = 0;
    int fd;
    struct termios old_cfg;
    struct termios new_cfg;
    fd = open(dev, flag);
    if(fd < 0){
        perror("open error");
        APP_LOG_ERROR("open error");
        return fd;
    }
    res = tcgetattr(fd, &old_cfg);
    if(res < 0){
        perror("tcget error");
        APP_LOG_ERROR("tcget error");
        return res;
    }
    memset(&new_cfg, 0, sizeof(struct termios));
    new_cfg.c_cflag |= CREAD; //接收使能
    new_cfg.c_cflag |= CLOCAL; //接收使能

    cfsetspeed(&new_cfg, B115200);
    new_cfg.c_cflag &= ~CSIZE;
    new_cfg.c_cflag |= CS8; //设置为8 位数据位

    //无校验
    new_cfg.c_cflag &= ~PARENB;
    new_cfg.c_iflag &= ~INPCK;
    // 将停止位设置为一个比特
    new_cfg.c_cflag &= ~CSTOPB;
    // read 函数非阻塞
    new_cfg.c_cc[VTIME] = 0;
    new_cfg.c_cc[VMIN] = 0;
    res = tcsetattr(fd, TCSANOW, &new_cfg);
    if(res < 0){
        perror("tcset error");
        APP_LOG_ERROR("tcset error");
        return res;
    }
    struct app_uart_info_t * app_uart_info = (struct app_uart_info_t *)malloc(sizeof(struct app_uart_info_t));
    if(app_uart_info == NULL){
        APP_LOG_ERROR("malloc error");
        return -1;
    }
    APP_LOG_INFO("open success");
    app_uart_info->fd = fd;
    app_uart_info->name = name;
    app_uart_info->used = 1;
    app_uart_info->dev = dev;
    int index = find_app_uart_info_empty();
    app_uart_info_arry[index] = app_uart_info;
    return res;
}
int app_uart_ioctrl(const char *name, uart_cfg_t* cfg){
    
    struct termios new_cfg = {0};   //将new_cfg对象清零
    int index = find_app_uart_info_by_name(name);
    int fd = app_uart_info_arry[index]->fd;
    speed_t speed;

    /* 设置为原始模式 */
    cfmakeraw(&new_cfg);

    /* 使能接收 */
    new_cfg.c_cflag |= CREAD;

    /* 设置波特率 */
    switch (cfg->baudrate) {
    case 1200: speed = B1200;
        break;
    case 1800: speed = B1800;
        break;
    case 2400: speed = B2400;
        break;
    case 4800: speed = B4800;
        break;
    case 9600: speed = B9600;
        break;
    case 19200: speed = B19200;
        break;
    case 38400: speed = B38400;
        break;
    case 57600: speed = B57600;
        break;
    case 115200: speed = B115200;
        break;
    case 230400: speed = B230400;
        break;
    case 460800: speed = B460800;
        break;
    case 500000: speed = B500000;
        break;
    default:    //默认配置为115200
        speed = B115200;
        printf("default baud rate: 115200\n");
        break;
    }

    if (0 > cfsetspeed(&new_cfg, speed)) {
        APP_LOG_ERROR("cfsetspeed error");
        return -1;
    }

    /* 设置数据位大小 */
    new_cfg.c_cflag &= ~CSIZE;  //将数据位相关的比特位清零
    switch (cfg->dbit) {
    case 5:
        new_cfg.c_cflag |= CS5;
        break;
    case 6:
        new_cfg.c_cflag |= CS6;
        break;
    case 7:
        new_cfg.c_cflag |= CS7;
        break;
    case 8:
        new_cfg.c_cflag |= CS8;
        break;
    default:    //默认数据位大小为8
        new_cfg.c_cflag |= CS8;
        APP_LOG_INFO("default data bit size: 8");
        break;
    }

    /* 设置奇偶校验 */
    switch (cfg->parity) {
    case 'N':       //无校验
        new_cfg.c_cflag &= ~PARENB;
        new_cfg.c_iflag &= ~INPCK;
        break;
    case 'O':       //奇校验
        new_cfg.c_cflag |= (PARODD | PARENB);
        new_cfg.c_iflag |= INPCK;
        break;
    case 'E':       //偶校验
        new_cfg.c_cflag |= PARENB;
        new_cfg.c_cflag &= ~PARODD; /* 清除PARODD标志，配置为偶校验 */
        new_cfg.c_iflag |= INPCK;
        break;
    default:    //默认配置为无校验
        new_cfg.c_cflag &= ~PARENB;
        new_cfg.c_iflag &= ~INPCK;
        APP_LOG_INFO("default parity: N");
        break;
    }

    /* 设置停止位 */
    switch (cfg->sbit) {
    case 1:     //1个停止位
        new_cfg.c_cflag &= ~CSTOPB;
        break;
    case 2:     //2个停止位
        new_cfg.c_cflag |= CSTOPB;
        break;
    default:    //默认配置为1个停止位
        new_cfg.c_cflag &= ~CSTOPB;
        APP_LOG_INFO("default stop bit size: 1");
        break;
    }

    /* 将MIN和TIME设置为0 */
    new_cfg.c_cc[VTIME] = 0;
    new_cfg.c_cc[VMIN] = 0;

    /* 清空缓冲区 */
    if (0 > tcflush(fd, TCIOFLUSH)) {
        fprintf(stderr, "tcflush error: %s\n", strerror(errno));
        return -1;
    }

    /* 写入配置、使配置生效 */
    if (0 > tcsetattr(fd, TCSANOW, &new_cfg)) {
        fprintf(stderr, "tcsetattr error: %s\n", strerror(errno));
        return -1;
    }

    /* 配置OK 退出 */
    return 0;
}
int app_uart_read(const char * name, uint8_t *buf, size_t size){
    int res = 0;
    // APP_LOG_INFO("name: %s", name);
    int index = find_app_uart_info_by_name(name);
    struct app_uart_info_t * app_uart_info = app_uart_info_arry[index];
    return read(app_uart_info->fd, buf, size);

}


void uart_read_handler(int sig, siginfo_t *info, void *context){
    APP_LOG_INFO("inter handler");
    if(SIGRTMIN != sig)
        return;
    uint8_t buf[64];
    uint16_t size = 64;
    /* 判断串口是否有数据可读 */
    if (POLL_IN == info->si_code) {
        for (int i = 0; i < UART_NR; i++) {
            if (app_uart_info_arry[i] == NULL || app_uart_info_arry[i]->used == 1) {
                struct app_uart_info_t* app_uart_info = app_uart_info_arry[i];
                APP_LOG_INFO("read cb uart app name [%s]", app_uart_info->name);
                read(app_uart_info->fd, buf, size);
                if(app_uart_info->cb != NULL)
                    app_uart_info->cb(buf, size);
            }
        }
    }
}
void async_read_cb(uint8_t* buf, uint16_t size){

}
void app_uart_async_read_init(const char * name, uart_async_cb cb){
    struct sigaction st;
    int flag;
    int index = find_app_uart_info_by_name(name);
    struct app_uart_info_t * app_uart_info = app_uart_info_arry[index];
    if(index < 0){
        APP_LOG_ERROR("find info error");
        return;
    }
    int fd = app_uart_info->fd;
    flag = fcntl(fd, F_GETFL); //获取flag
    flag |= O_ASYNC;
    fcntl(fd, F_SETOWN, getpid()); //设置io的所有者
    fcntl(fd, F_SETSIG, SIGRTMIN); //指定实时信号
    
    st.sa_sigaction = uart_read_handler;
    st.sa_flags = SA_SIGINFO;
    sigemptyset(&st.sa_mask);
    sigaction(SIGRTMIN, &st, NULL);

    app_uart_info_arry[index]->cb = cb;
}
int app_uart_write(const char * name, uint8_t *buf, size_t size){
    int res = 0;
    APP_LOG_INFO("name: %s", name);
    int index = find_app_uart_info_by_name(name);
    struct app_uart_info_t * app_uart_info = app_uart_info_arry[index];
    write(app_uart_info->fd, buf, size);
    return res;
}
void app_uart_close(const char * name){
    int index = find_app_uart_info_by_name(name);
    struct app_uart_info_t * app_uart_info = app_uart_info_arry[index];
    close(app_uart_info->fd);
    free(app_uart_info);
}
//对以打开的串口进行轮询
int app_uart_poll(char *name){
    int res = 0;
    int i = 0;
    while(1) {
        i %= UART_NR;
        if (app_uart_info_arry[i] == NULL || app_uart_info_arry[i]->used == 1) {
            memcpy(name, app_uart_info_arry[i]->name, sizeof(app_uart_info_arry[i]->name));
            break;
        }
        i++;
    }
    return res;
}


