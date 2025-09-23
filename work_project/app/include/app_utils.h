#ifndef __UTILS_H
#define __UTILS_H
#include <stdio.h>
#include <time.h>
#include "app_camera.h"
// 定义日志级别
#define DEBUG 0
#define INFO  1
#define WARN  2
#define ERROR 3
#define THREAD_COUNT 1

static const char *log_level_strings[] = {
    "DEBUG",
    "INFO",
    "WARN",
    "ERROR"
};
#define APP_LOG(level, fmt, ...) \
    do { \
        if (level >= DEBUG && level <= ERROR) { \
            time_t now = time(NULL); \
            struct tm *t = localtime(&now); \
            char time_str[20]; \
            strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", t); \
            fprintf(stderr, "[%s] %s:%d %s: " fmt "\n", time_str, __FILE__, __LINE__, log_level_strings[level], ##__VA_ARGS__); \
        } \
    } while (0)
#define APP_LOG_DEBUG(fmt, ...) APP_LOG(DEBUG, fmt, ##__VA_ARGS__)
#define APP_LOG_INFO(fmt, ...)  APP_LOG(INFO,  fmt, ##__VA_ARGS__)
#define APP_LOG_WARN(fmt, ...)  APP_LOG(WARN,  fmt, ##__VA_ARGS__)
#define APP_LOG_ERROR(fmt, ...) APP_LOG(ERROR, fmt, ##__VA_ARGS__)



void exec_init();
int exec_shell();
#endif // !__UTILS_H
