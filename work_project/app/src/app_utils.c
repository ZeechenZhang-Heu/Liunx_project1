#include "app_config.h"
#include "app_utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>
#include "app_camera.h"
char *shell_args[THREAD_COUNT][27] = {
    {
        "ffmpeg", 
        "-f", "video4linux2", 
        "-s", "320x240", 
        "-i", CAMERA_NAME, 
        "-c:v", "libx264", 
        "-preset", "ultrafast", 
        "-tune", "zerolatency", 
        "-b:v", "300k", 
        "-bufsize", "1000k",
        "-f", "rtsp", 
        "-rtsp_transport", "tcp",
        "rtsp://192.168.123.3:8554/mystream", 
        NULL
    },
};
pid_t pid_array[THREAD_COUNT];
void kill_process(void *arg){
    int i=0;
    if(arg == NULL){
    APP_LOG_INFO("ctrl -c");
        for(i=0;i<THREAD_COUNT;i++){
            if(pid_array[i]>0){
                pid_array[i] = 0;
                APP_LOG_INFO("kill %s", shell_args[i][0]);
                kill(pid_array[i], SIGKILL);
            }
        }
    }else{
        i = (int)arg;
        if(pid_array[i] > 0){
            pid_array[i] = 0;
            APP_LOG_INFO("kill %s", shell_args[i][0]);
            kill(pid_array[i], SIGKILL);
        }
    }
}
void deamon_exit(){

    kill_process(NULL);
}
void exec_init(){
    struct sigaction sa;
    sa.sa_handler = deamon_exit;
    sigemptyset(&sa.sa_mask);
    sigaddset(&sa.sa_mask, SIGINT);
    sigaddset(&sa.sa_mask, SIGTERM);
    sigaddset(&sa.sa_mask, SIGQUIT);
    sa.sa_flags = 0;
    // 使用 sigaction 函数设置信号处理程序
    if (sigaction(SIGINT, &sa, NULL) == -1) {
        perror("sigaction");
        exit(1);
    }
    if (sigaction(SIGTERM, &sa, NULL) == -1) {
        perror("sigaction");
        exit(1);
    }
    if (sigaction(SIGQUIT, &sa, NULL) == -1) {
        perror("sigaction");
        exit(1);
    }
    signal(SIGCHLD, SIG_IGN);
}
int exec_shell(){
    int i=0;
    int num_commands = sizeof(shell_args) / sizeof(shell_args[0]);
    APP_LOG_INFO("num commands %d",num_commands);
    for (i= 0; i < num_commands; ++i) {
        pid_t pid = fork();
        pid_array[i] = pid;
        if (pid < 0) {
            // 创建进程失败root
            perror("fork");
            return 1;
        } else if (pid == 0) {
            // 子进程：执行命令
            execvp(shell_args[i][0], (char *const *)shell_args[i]);
            // execvp 只有在失败时才会返回
            perror("execvp");
            _exit(1);  // 使用 _exit 代替 exit，防止冲洗缓冲区
        }
    }
}
int  exec_shell_by_cmd(const char **cmd){
    pid_t pid = fork();
    APP_LOG_INFO("%s", cmd[0]);

    if (pid < 0) {
        // 创建进程失败root
        perror("fork");
        return 1;
    } else if (pid == 0) {
        // 子进程：执行命令
        execvp(cmd[0], cmd);
        // execvp 只有在失败时才会返回
        perror("execvp");
        _exit(1);  // 使用 _exit 代替 exit，防止冲洗缓冲区
    }
}