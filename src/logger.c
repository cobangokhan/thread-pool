#include "logger.h"
#include "common.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>
#include <pthread.h>

static FILE            *log_fp     = NULL;
static pthread_mutex_t  log_mutex  = PTHREAD_MUTEX_INITIALIZER;

int logger_init(const char *filename) {
    pthread_mutex_lock(&log_mutex);
    if (log_fp != NULL) {
        pthread_mutex_unlock(&log_mutex);
        return STATUS_SUCCESS;
    }
    log_fp = fopen(filename, "w");
    if (!log_fp) {
        pthread_mutex_unlock(&log_mutex);
        perror("logger_init: fopen");
        return STATUS_FILE_ERROR;
    }
    pthread_mutex_unlock(&log_mutex);
    return STATUS_SUCCESS;
}

void logger_close(void) {
    pthread_mutex_lock(&log_mutex);
    if (log_fp) {
        fclose(log_fp);
        log_fp = NULL;
    }
    pthread_mutex_unlock(&log_mutex);
}

static const char *level_to_string(LogLevel level) {
    switch (level) {
        case LOG_INFO:    return "INFO";
        case LOG_WARNING: return "WARNING";
        case LOG_ERROR:   return "ERROR";
        default:          return "UNKNOWN";
    }
}

void log_message(LogLevel level, const char *format, ...) {
    pthread_mutex_lock(&log_mutex);
    if (!log_fp) {
        pthread_mutex_unlock(&log_mutex);
        return;
    }

    time_t now = time(NULL);
    struct tm tm_info;
    localtime_r(&now, &tm_info);
    char time_buf[32];
    strftime(time_buf, sizeof(time_buf), "%Y-%m-%d %H:%M:%S", &tm_info);

    fprintf(log_fp, "[%s] [%s] ", time_buf, level_to_string(level));

    va_list args;
    va_start(args, format);
    vfprintf(log_fp, format, args);
    va_end(args);

    fprintf(log_fp, "\n");
    fflush(log_fp);
    pthread_mutex_unlock(&log_mutex);
}