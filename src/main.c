#include "common.h"
#include "queue.h"
#include "thread_pool.h"
#include "task.h"
#include "logger.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static void print_usage(const char *progname) {
    fprintf(stderr, "Usage: %s <tasks_file> <thread_count>\n", progname);
}

static void print_summary(ThreadPool *pool, int total_loaded,
                          double total_time_ms) {
    printf("\n=== Thread Pool Summary ===\n");
    printf("Total tasks loaded     : %d\n", total_loaded);
    printf("Total tasks processed  : %d\n", pool->total_processed);
    printf("Thread count           : %d\n", pool->num_threads);
    printf("Maximum queue size     : %d\n", pool->max_queue_size);
    printf("Total execution time   : %.2f ms\n", total_time_ms);
    if (pool->total_processed > 0) {
        printf("Average task time      : %.2f ms\n",
               total_time_ms / pool->total_processed);
    }
    printf("\nThread usage:\n");
    for (int i = 0; i < pool->num_threads; i++) {
        printf("Thread %d -> %d tasks\n", i + 1, pool->thread_task_counts[i]);
    }
    printf("\n");
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        print_usage(argv[0]);
        return 1;
    }

    const char *tasks_file  = argv[1];
    int         num_threads = atoi(argv[2]);
    if (num_threads <= 0) {
        fprintf(stderr, "Thread count must be positive\n");
        return 1;
    }

    if (logger_init("log.txt") != STATUS_SUCCESS) {
        fprintf(stderr, "Logger could not be started\n");
        return 1;
    }
    log_message(LOG_INFO, "System starting with %d threads", num_threads);

    TaskQueue queue;
    if (queue_init(&queue, DEFAULT_QUEUE_CAPACITY) != STATUS_SUCCESS) {
        fprintf(stderr, "Queue could not be initialized\n");
        logger_close();
        return 1;
    }
    log_message(LOG_INFO, "Queue initialized (capacity %d)",
                DEFAULT_QUEUE_CAPACITY);

    ThreadPool pool;
    if (thread_pool_init(&pool, num_threads, &queue) != STATUS_SUCCESS) {
        fprintf(stderr, "Thread pool could not be initialized\n");
        queue_destroy(&queue);
        logger_close();
        return 1;
    }

    struct timespec t_start, t_end;
    clock_gettime(CLOCK_MONOTONIC, &t_start);

    if (thread_pool_start(&pool) != STATUS_SUCCESS) {
        fprintf(stderr, "Thread pool could not be started\n");
        queue_signal_shutdown(&queue);
        thread_pool_destroy(&pool);
        queue_destroy(&queue);
        logger_close();
        return 1;
    }

    FILE *fp = fopen(tasks_file, "r");
    if (!fp) {
        perror("fopen tasks_file");
        fprintf(stderr, "Task file could not be opened: %s\n", tasks_file);
        log_message(LOG_ERROR, "Task file could not be opened: %s", tasks_file);
        queue_signal_shutdown(&queue);
        thread_pool_join(&pool);
        thread_pool_destroy(&pool);
        queue_destroy(&queue);
        logger_close();
        return 1;
    }

    char line[MAX_LINE_LENGTH];
    int  task_id      = 0;
    int  total_loaded = 0;

    while (fgets(line, sizeof(line), fp)) {
        trim_newline(line);
        if (line[0] == '\0' || line[0] == '#') continue;

        Task task;
        memset(&task, 0, sizeof(Task));
        task_id++;

        if (parse_task_line(line, &task, task_id) != STATUS_SUCCESS) {
            fprintf(stderr, "Invalid task line skipped: %s\n", line);
            log_message(LOG_WARNING, "Invalid task line skipped: %s", line);
            continue;
        }

        clock_gettime(CLOCK_MONOTONIC, &task.enqueue_time);
        if (queue_push(&queue, task) != STATUS_SUCCESS) {
            log_message(LOG_ERROR, "Could not push task %d", task_id);
            continue;
        }
        log_message(LOG_INFO, "Task %d added to queue (%s)",
                    task_id, task_type_to_string(task.type));
        total_loaded++;
    }
    fclose(fp);

    log_message(LOG_INFO, "All tasks loaded (%d total). Signalling shutdown.",
                total_loaded);
    queue_signal_shutdown(&queue);

    thread_pool_join(&pool);

    clock_gettime(CLOCK_MONOTONIC, &t_end);
    double total_time_ms = timespec_to_ms(t_start, t_end);

    pool.max_queue_size = queue.peak_count;
    print_summary(&pool, total_loaded, total_time_ms);
    log_message(LOG_INFO, "System shutting down");

    thread_pool_destroy(&pool);
    queue_destroy(&queue);
    logger_close();
    return 0;
}