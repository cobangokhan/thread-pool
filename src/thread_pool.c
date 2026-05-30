#include "thread_pool.h"
#include "common.h"
#include "task.h"
#include "logger.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct {
    ThreadPool *pool;
    int         thread_index;
} WorkerArg;

int thread_pool_init(ThreadPool *pool, int num_threads, TaskQueue *queue) {
    if (!pool || num_threads <= 0 || !queue) return STATUS_ERROR;

    pool->threads = (pthread_t *)malloc(sizeof(pthread_t) * num_threads);
    if (!pool->threads) return STATUS_ERROR;

    pool->thread_task_counts = (int *)calloc(num_threads, sizeof(int));
    if (!pool->thread_task_counts) {
        free(pool->threads);
        return STATUS_ERROR;
    }

    pool->num_threads     = num_threads;
    pool->queue           = queue;
    pool->total_processed = 0;
    pool->max_queue_size  = 0;

    if (pthread_mutex_init(&pool->stats_mutex, NULL) != 0) {
        free(pool->threads);
        free(pool->thread_task_counts);
        return STATUS_ERROR;
    }

    return STATUS_SUCCESS;
}

int thread_pool_start(ThreadPool *pool) {
    if (!pool) return STATUS_ERROR;

    for (int i = 0; i < pool->num_threads; i++) {
        WorkerArg *arg = (WorkerArg *)malloc(sizeof(WorkerArg));
        if (!arg) return STATUS_THREAD_ERROR;
        arg->pool         = pool;
        arg->thread_index = i;

        if (pthread_create(&pool->threads[i], NULL, worker_routine, arg) != 0) {
            free(arg);
            perror("pthread_create");
            log_message(LOG_ERROR, "Thread %d could not be created", i + 1);
            return STATUS_THREAD_ERROR;
        }
        log_message(LOG_INFO, "Thread %d started", i + 1);
    }
    return STATUS_SUCCESS;
}

int thread_pool_join(ThreadPool *pool) {
    if (!pool) return STATUS_ERROR;

    for (int i = 0; i < pool->num_threads; i++) {
        pthread_join(pool->threads[i], NULL);
        log_message(LOG_INFO, "Thread %d joined", i + 1);
    }
    return STATUS_SUCCESS;
}

int thread_pool_destroy(ThreadPool *pool) {
    if (!pool) return STATUS_ERROR;

    pthread_mutex_destroy(&pool->stats_mutex);
    if (pool->threads) {
        free(pool->threads);
        pool->threads = NULL;
    }
    if (pool->thread_task_counts) {
        free(pool->thread_task_counts);
        pool->thread_task_counts = NULL;
    }
    return STATUS_SUCCESS;
}

void *worker_routine(void *arg) {
    WorkerArg *warg = (WorkerArg *)arg;
    ThreadPool *pool = warg->pool;
    int idx = warg->thread_index;
    free(warg);

    char result_buffer[1024];

    while (1) {
        Task task;
        int rc = queue_pop(pool->queue, &task);
        if (rc == STATUS_QUEUE_EMPTY) {
            log_message(LOG_INFO, "Thread %d shutting down", idx + 1);
            break;
        }
        if (rc != STATUS_SUCCESS) {
            log_message(LOG_ERROR, "Thread %d could not pop task (code %d)",
                        idx + 1, rc);
            continue;
        }

        clock_gettime(CLOCK_MONOTONIC, &task.start_time);

        log_message(LOG_INFO, "Thread %d processing task %d (%s)",
                    idx + 1, task.task_id, task_type_to_string(task.type));

        int prc = process_task(&task, result_buffer, sizeof(result_buffer));

        clock_gettime(CLOCK_MONOTONIC, &task.end_time);
        double elapsed = timespec_to_ms(task.start_time, task.end_time);

        if (prc == STATUS_SUCCESS) {
            printf("[Thread %d] Task %d: %s\n",
                   idx + 1, task.task_id, result_buffer);
            log_message(LOG_INFO, "Task %d completed in %.2f ms: %s",
                        task.task_id, elapsed, result_buffer);
        } else {
            fprintf(stderr, "[Thread %d] Task %d FAILED: %s\n",
                    idx + 1, task.task_id, result_buffer);
            log_message(LOG_ERROR, "Task %d failed (code %d): %s",
                        task.task_id, prc, result_buffer);
        }

        pthread_mutex_lock(&pool->stats_mutex);
        pool->thread_task_counts[idx]++;
        pool->total_processed++;
        pthread_mutex_unlock(&pool->stats_mutex);
    }

    return NULL;
}