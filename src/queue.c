#include "queue.h"
#include "common.h"
#include <stdlib.h>
#include <string.h>

int queue_init(TaskQueue *queue, int capacity) {
    if (!queue || capacity <= 0) return STATUS_ERROR;

    queue->tasks = (Task *)malloc(sizeof(Task) * capacity);
    if (!queue->tasks) return STATUS_ERROR;

    queue->front       = 0;
    queue->rear        = 0;
    queue->count       = 0;
    queue->peak_count  = 0;
    queue->capacity    = capacity;
    queue->shutdown    = 0;

    if (pthread_mutex_init(&queue->mutex, NULL) != 0) {
        free(queue->tasks);
        return STATUS_ERROR;
    }
    if (pthread_cond_init(&queue->not_empty, NULL) != 0) {
        pthread_mutex_destroy(&queue->mutex);
        free(queue->tasks);
        return STATUS_ERROR;
    }
    if (pthread_cond_init(&queue->not_full, NULL) != 0) {
        pthread_cond_destroy(&queue->not_empty);
        pthread_mutex_destroy(&queue->mutex);
        free(queue->tasks);
        return STATUS_ERROR;
    }

    return STATUS_SUCCESS;
}

int queue_destroy(TaskQueue *queue) {
    if (!queue) return STATUS_ERROR;

    pthread_mutex_destroy(&queue->mutex);
    pthread_cond_destroy(&queue->not_empty);
    pthread_cond_destroy(&queue->not_full);

    if (queue->tasks) {
        free(queue->tasks);
        queue->tasks = NULL;
    }
    return STATUS_SUCCESS;
}

int queue_push(TaskQueue *queue, Task task) {
    if (!queue) return STATUS_ERROR;

    pthread_mutex_lock(&queue->mutex);

    while (queue->count == queue->capacity && !queue->shutdown) {
        pthread_cond_wait(&queue->not_full, &queue->mutex);
    }

    if (queue->shutdown) {
        pthread_mutex_unlock(&queue->mutex);
        return STATUS_ERROR;
    }

    queue->tasks[queue->rear] = task;
    queue->rear = (queue->rear + 1) % queue->capacity;
    queue->count++;
    if (queue->count > queue->peak_count) {
        queue->peak_count = queue->count;
    }

    pthread_cond_signal(&queue->not_empty);
    pthread_mutex_unlock(&queue->mutex);
    return STATUS_SUCCESS;
}

int queue_pop(TaskQueue *queue, Task *task) {
    if (!queue || !task) return STATUS_ERROR;

    pthread_mutex_lock(&queue->mutex);

    while (queue->count == 0 && !queue->shutdown) {
        pthread_cond_wait(&queue->not_empty, &queue->mutex);
    }

    if (queue->count == 0 && queue->shutdown) {
        pthread_mutex_unlock(&queue->mutex);
        return STATUS_QUEUE_EMPTY;
    }

    *task = queue->tasks[queue->front];
    queue->front = (queue->front + 1) % queue->capacity;
    queue->count--;

    pthread_cond_signal(&queue->not_full);
    pthread_mutex_unlock(&queue->mutex);
    return STATUS_SUCCESS;
}

void queue_signal_shutdown(TaskQueue *queue) {
    if (!queue) return;
    pthread_mutex_lock(&queue->mutex);
    queue->shutdown = 1;
    pthread_cond_broadcast(&queue->not_empty);
    pthread_cond_broadcast(&queue->not_full);
    pthread_mutex_unlock(&queue->mutex);
}

int queue_is_empty(TaskQueue *queue) {
    if (!queue) return 1;
    pthread_mutex_lock(&queue->mutex);
    int empty = (queue->count == 0);
    pthread_mutex_unlock(&queue->mutex);
    return empty;
}

int queue_is_full(TaskQueue *queue) {
    if (!queue) return 0;
    pthread_mutex_lock(&queue->mutex);
    int full = (queue->count == queue->capacity);
    pthread_mutex_unlock(&queue->mutex);
    return full;
}