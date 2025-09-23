#ifndef    __APP_UART_H
#define    __APP_UART_H
#include <stdint.h>
#include <stddef.h>
typedef void (*uart_async_cb)(uint8_t *buf, uint16_t size);
typedef struct uart_hardware_cfg {
    unsigned int baudrate;      /* 波特率 */
    unsigned char dbit;         /* 数据位 */
    char parity;                /* 奇偶校验 */
    unsigned char sbit;         /* 停止位 */
} uart_cfg_t;
int app_uart_read(const char * name, uint8_t *buf, size_t size);
int app_uart_ioctrl(const char *name, uart_cfg_t* cfg);
int app_uart_open(const char *dev, int flag, const char *name);
void app_uart_async_read_init(const char * name, uart_async_cb cb);
int app_uart_write(const char * name, uint8_t *buf, size_t size);
void app_uart_close(const char * name);
int app_uart_poll(char *name);
#endif