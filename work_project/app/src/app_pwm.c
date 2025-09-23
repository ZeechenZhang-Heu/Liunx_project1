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
#include "app_pwm.h"
#define SERVO_ROATE_PER_ONE_DEGREE_VALUE  11111
#define SERVO_PERIOD "20000000" //20ms PWM周期
#define SERVO_ROART_90_DEGREE  "1500000" //90°对应1.5ms脉宽 
struct pwm_info_t{
    int8_t angle;
    int fd_export;
    int fd_unexport;
    int fd_period;
    int fd_duty;
    int fd_enable;
    char period[10];        // 周期值字符串
    char duty[10];          // 占空比值字符串
    uint32_t servo_angle;   // 当前舵机角度
}; 
struct pwm_info_t* pwm_init(const char *pwm_path){
    int ret;
    char * unexport;
    char * export;
    char * enable;
    char * period;
    char * duty;
    struct pwm_info_t* pwm_info = malloc(sizeof(struct pwm_info_t));
    if(pwm_info == NULL){
        APP_LOG_ERROR("pwm malloc error");
    }
    if(pwm_path == PWM2_CHIP_PATH){
        unexport = PWM2_UNEXPORT_PATH;
        export = PWM2_EXPORT_PATH;
        enable = PWM2_ENABLE_PATH;
        period = PWM2_PERIOD_PATH;
        duty = PWM2_DUTY_PATH;
    }else{
        unexport = PWM3_UNEXPORT_PATH;
        export = PWM3_EXPORT_PATH;
        enable = PWM3_ENABLE_PATH;
        period = PWM3_PERIOD_PATH;
        duty = PWM3_DUTY_PATH;
    } 
    pwm_info->fd_unexport = open(unexport, O_WRONLY);
    if(pwm_info->fd_unexport < 0){
        perror("pwm3 open export error");
        free(pwm_info);
        return NULL;
    }
    ret = write(pwm_info->fd_unexport, "0", 1);
    pwm_info->fd_export = open(export, O_WRONLY);
    if (pwm_info->fd_export < 0) {
        perror("pwm3 open export error");
        free(pwm_info);
        return NULL;
    }
    
    ret = write(pwm_info->fd_export, "0", 1);
    if (ret < 0) {
        perror("pwm3 write export error");
        close(pwm_info->fd_export);
        free(pwm_info);
        return NULL;
    }
    close(pwm_info->fd_export);

    // Open enable file
    pwm_info->fd_enable = open(enable, O_WRONLY);
    if (pwm_info->fd_enable < 0) {
        perror("pwm3 open enable error");
        free(pwm_info);
        return NULL;
    }
    ret = write(pwm_info->fd_export, "1", 1);

    // Open period file
    pwm_info->fd_period = open(period, O_WRONLY);
    if (pwm_info->fd_period < 0) {
        perror("pwm3 open period error");
        close(pwm_info->fd_enable);
        free(pwm_info);
        return NULL;
    }

    // Open duty_cycle file
    pwm_info->fd_duty = open(duty, O_WRONLY);
    if (pwm_info->fd_duty < 0) {
        perror("pwm3 open duty error");
        close(pwm_info->fd_enable);
        close(pwm_info->fd_period);
        free(pwm_info);
        return NULL;
    }
    APP_LOG_INFO("pwm init success");
    // Initialization successful
    return pwm_info;
}
//周期设置
int set_pwm_period(struct pwm_info_t* pwm_info, const char *period) {
    if (pwm_info == NULL) {
        return -1;
    }
    int ret = write(pwm_info->fd_period, period, strlen(period));
    if (ret < 0) {
        perror("set pwm period failed");
        APP_LOG_ERROR("set pwm period failed");
        return -1;
    }
    strncpy(pwm_info->period, period, sizeof(pwm_info->period) - 1);
    pwm_info->period[sizeof(pwm_info->period) - 1] = '\0'; // 确保字符串以null结尾
    APP_LOG_INFO("set pwm period success");
    return 0;
}

int set_pwm_duty(struct pwm_info_t *pwm_info, const char *duty) {
    if (pwm_info == NULL) {
        return -1;
    }
    int ret = write(pwm_info->fd_duty, duty, strlen(duty));
    if (ret < 0) {
        APP_LOG_ERROR("set pwm duty failed");
        return -1;
    }
    strncpy(pwm_info->duty, duty, sizeof(pwm_info->duty) - 1);
    pwm_info->duty[sizeof(pwm_info->duty) - 1] = '\0'; // 确保字符串以null结尾
    APP_LOG_INFO("set pwm duty success");
    return 0;
}

int servo_init(struct pwm_info_t *pwm_info){
    if(pwm_info == NULL)return -1;
    int ret = set_pwm_period(pwm_info, SERVO_PERIOD);
    if(ret < 0){
        return -1;
    }
    ret = set_pwm_duty(pwm_info, SERVO_ROART_90_DEGREE);
    if(ret < 0){
        return -1;
    }
    pwm_info->servo_angle = 90;
    return 0;
}

int set_servo_angle_by_current_angle(struct pwm_info_t *pwm_info, int angle){
    if(pwm_info == NULL)return -EINVAL;
    int current_angle = pwm_info->servo_angle + angle;
    APP_LOG_INFO("currnt angle %d", current_angle);
    if(current_angle > 180 || current_angle < 0){
        APP_LOG_WARN("current angle is error %d", current_angle);
        return -EINVAL;
    }
    // snprintf(pwm_info->servo_angle, sizeof(pwm_info->servo_angle), "%d", current_angle);
    uint32_t value = strtoul(pwm_info->duty, NULL, 10) + angle *SERVO_ROATE_PER_ONE_DEGREE_VALUE;
    char duty[10];
    snprintf(duty, sizeof(duty), "%u", value);
    int res = set_pwm_duty(pwm_info, duty);
    if(res < 0) return -1;
    return 0;
}
int pwm_close(struct pwm_info_t *pwm_info){
    int ret = write(pwm_info->fd_unexport, "0", 1);
    ret = write(pwm_info->fd_export, "0", 1);
    if(pwm_info == NULL)
        return;
    free(pwm_info);

}
// int set_servo_angle_by_absolute_angle(struct pwm_info_t *pwm_info, int angle){
//     if(pwm_info == NULL)return -EINVAL;
//     if(angle > 180 || angle < 0){
//         APP_LOG_WARN("angle is error %d", angle);
//         return -EINVAL;
//     }
//     uint32_t value = (1500000 + (angle - 90)  *SERVO_ROATE_PER_ONE_DEGREE_VALUE);
//     pwm_info->servo_angle = angle;
//     int res = set_pwm_duty(pwm_info, &value);
//     if(res < 0) return -1;
//     return 0;
// }
/********** pwm main test ***********/
int main(){
    struct pwm_info_t *pwm_info3 = pwm_init(PWM3_CHIP_PATH);
    struct pwm_info_t *pwm_info2 = pwm_init(PWM2_CHIP_PATH);
    servo_init(pwm_info3);
    servo_init(pwm_info2);
    sleep(3);
    set_servo_angle_by_current_angle(pwm_info3, -90);    
    set_servo_angle_by_current_angle(pwm_info2, -90);
    pwm_close(pwm_info2);
    pwm_close(pwm_info3);
}