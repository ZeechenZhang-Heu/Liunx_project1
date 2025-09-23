#include "app_config.h"
#include "app_utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>
#include "app_camera.h"
#include <time.h>
void take_photos(){
    char name[64];
    char timestamp[32];
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    strftime(timestamp, sizeof(timestamp), "%Y%m%d_%H%M%S", t);
    snprintf(name, sizeof(name), "snapshot_%s.jpg", timestamp);
    char * take_photo[] = {
        "ffmpeg",
        "-f", "video4linux2",
        "-i", CAMERA_NAME,
        "-vframes", "1",
        "-q:v", "2",
        name,
        NULL,
    };
    kill_process((void  *)0);
    exec_shell_by_cmd(take_photo);
    sleep(2); // 休眠2秒
    exec_shell();
    pause();
}