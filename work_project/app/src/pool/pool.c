#include "pool.h"
#include "errno.h"
#include "app_utils.h"
#define MAX_THREADS_COUNT 10
void *thread_func(void *arg);
enum POOL_EXIT_FLAG{hard,soft};
enum POOL_EXIT_FLAG pool_exit_flag; // 用于任务的判断退出条件
threadpool_t * threadpool_create(uint16_t num_threads){
    if(num_threads < 0 || num_threads > MAX_THREADS_COUNT) return NULL;
    threadpool_t * pool = malloc(sizeof(threadpool_t));
    if(pool == NULL) {
        APP_LOG_ERROR("malloc error");
        perror("faile to allocate memory for threadpool");
        return NULL;
    }
    pthread_mutex_init(&pool->muext, NULL);
    pthread_cond_init(&pool->cond, NULL);
    pool->thread_count = num_threads;
    pool->task_count = 0;
    pool->threads = (pthread_t *)malloc(num_threads * sizeof(pthread_t));
    if(pool->threads == NULL){
        perror("Failed to allocate memory for threads");
        free(pool);
        return NULL;
    }
    pool->shutdown = 0;
    pool->task_queue = NULL;
    for(int i=0;i<num_threads;i++){
        if(pthread_create(&pool->threads[i], NULL, thread_func, (void *)pool)!=0){
            perror("Failed to create thread");
            threadpool_destory(pool);
            return NULL;
        }
    }
    return pool;
}
void threadpool_destory(threadpool_t *pool){
    if(pool == NULL)return;
    pool_exit_flag = 0;
    pthread_mutex_lock(&pool->muext);
    pool->shutdown = 1;
    pthread_cond_broadcast(&pool->cond);  // 唤醒等待队列的所有线程
    pthread_mutex_unlock(&pool->muext);
    for (uint16_t i = 0; i < pool->thread_count; ++i) {
        pthread_join(pool->threads[i], NULL);
    }
    pthread_cond_destroy(&pool->cond);
    free(pool->threads);
    while(pool->task_queue != NULL){
        task_t *current = pool->task_queue->next;
        free(pool->task_queue);
        pool->task_queue = current;
    }
    pthread_mutex_destroy(&pool->muext);
    free(pool);

}
int threadpool_add_task(threadpool_t *pool, void (*function)(void *arg), void *arg){
    if(pool == NULL || function == NULL)return -EINVAL;
    pthread_mutex_lock(&pool->muext);
    if(pool->task_count > MAX_THREADS_COUNT){
        APP_LOG_ERROR("current tasks are full");
        pthread_mutex_unlock(&pool->muext);
        return -1;
    }
    pthread_mutex_unlock(&pool->muext);
    task_t *new_task = malloc(sizeof(task_t));
    new_task->function = function;
    new_task->arg = arg;
    new_task->next = NULL;
    
    pthread_mutex_lock(&pool->muext);
    if(pool->task_queue == NULL){
        pool->task_queue = new_task;
    }else{ // 按顺序插入
        task_t *current = pool->task_queue;
        while(current->next != NULL){
            current = current->next;
        }
        current->next = new_task;
    }
    pool->task_count++;
    pthread_cond_signal(&pool->cond); // 唤醒等待队列上的至少一个线程，唤醒的线程不确定
    pthread_mutex_unlock(&pool->muext);
}
void *thread_func(void *arg){
    threadpool_t *pool = (threadpool_t *)arg;
    while(1){
        pthread_mutex_lock(&pool->muext);
        while (pool->task_count == 0 && !pool->shutdown)
        {
            pthread_cond_wait(&pool->cond, &pool->muext);
        }
        if(pool->shutdown == 1&&pool->task_count == 0){
            pthread_mutex_unlock(&pool->muext);
            pthread_exit(NULL);
        }

        task_t *task = pool->task_queue;
        if (task != NULL) {
            pool->task_queue = task->next;
            pool->task_count--;
        }
        pthread_mutex_unlock(&pool->muext);
        if (task != NULL) {
            task->function(task->arg);
            free(task);
        }
    }
}
/* ************thread pool test************ */

// void task1(void *arg) {
//     while(1) {
//         printf("Task 1 is running\n");
//         sleep(1);
//     }
// }

// void task2(void *arg) {
//     while(1) {
//         printf("Task 2 is running\n");
//         sleep(1);
//     }
// }

// void task3(void *arg) {
//     while(1) {
//         printf("Task 3 is running\n");
//         sleep(1);
//     }
// }
// int main() {
//     threadpool_t *pool = threadpool_create(3);
//     if (pool == NULL) {
//         fprintf(stderr, "Failed to create thread pool\n");
//         return -1;
//     }

//     threadpool_add_task(pool, task1, NULL);
//     threadpool_add_task(pool, task2, NULL);
//     threadpool_add_task(pool, task3, NULL);

//     // 让主线程休眠以观察任务执行
//     while (1) {
//         sleep(10);
//     }

//     threadpool_destroy(pool);

//     return 0;
// }