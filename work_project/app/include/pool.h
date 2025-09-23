#ifndef  __POOL_H
#define  __POOL_H
#include <stdlib.h>
#include <stdint.h>
#include <pthread.h>
typedef struct task{
    void (*function)(void *arg);
    void *arg;
    struct task *next;
}task_t;  // 注意这里不能写成 typedef struct {}task_t;因为最开始没能进行完整的初始化流程。

typedef struct
{
    pthread_mutex_t muext;
    pthread_cond_t cond;
    uint16_t thread_count;
    pthread_t *threads;
    uint16_t task_count;
    task_t *task_queue;
    int shutdown;                 // 关闭标志

}threadpool_t;
void threadpool_destory(threadpool_t *pool);
threadpool_t * threadpool_create(uint16_t num_threads);
int threadpool_add_task(threadpool_t *pool, void (*function)(void *arg), void *arg);
#endif