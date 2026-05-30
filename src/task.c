#include "task.h"
#include "common.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *task_type_to_string(TaskType type) {
    switch (type) {
        case TASK_PRIME:      return "PRIME";
        case TASK_LINE_COUNT: return "LINECOUNT";
        case TASK_CHAR_COUNT: return "CHARCOUNT";
        default:              return "UNKNOWN";
    }
}

int parse_task_line(const char *line, Task *task, int task_id) {
    if (!line || !task) return STATUS_INVALID_TASK;

    char keyword[64];
    char arg[MAX_FILENAME_LENGTH];

    if (sscanf(line, "%63s %255s", keyword, arg) != 2) {
        return STATUS_INVALID_TASK;
    }

    task->task_id = task_id;
    task->number = 0;
    task->filename[0] = '\0';

    if (strcmp(keyword, "PRIME") == 0) {
        task->type = TASK_PRIME;
        task->number = atoi(arg);
        if (task->number < 2) return STATUS_INVALID_TASK;
    } else if (strcmp(keyword, "LINECOUNT") == 0) {
        task->type = TASK_LINE_COUNT;
        strncpy(task->filename, arg, MAX_FILENAME_LENGTH - 1);
        task->filename[MAX_FILENAME_LENGTH - 1] = '\0';
    } else if (strcmp(keyword, "CHARCOUNT") == 0) {
        task->type = TASK_CHAR_COUNT;
        strncpy(task->filename, arg, MAX_FILENAME_LENGTH - 1);
        task->filename[MAX_FILENAME_LENGTH - 1] = '\0';
    } else {
        return STATUS_INVALID_TASK;
    }

    return STATUS_SUCCESS;
}

static int is_prime(int n) {
    if (n < 2) return 0;
    if (n == 2) return 1;
    if (n % 2 == 0) return 0;
    for (int i = 3; (long long)i * i <= n; i += 2) {
        if (n % i == 0) return 0;
    }
    return 1;
}

static int count_lines(const char *filename, long *out_lines) {
    FILE *fp = fopen(filename, "r");
    if (!fp) return STATUS_FILE_ERROR;

    long lines = 0;
    int  ch, prev = '\n';
    while ((ch = fgetc(fp)) != EOF) {
        if (ch == '\n') lines++;
        prev = ch;
    }
    if (prev != '\n') lines++;

    fclose(fp);
    *out_lines = lines;
    return STATUS_SUCCESS;
}

static int count_chars(const char *filename, long *out_chars) {
    FILE *fp = fopen(filename, "r");
    if (!fp) return STATUS_FILE_ERROR;

    long chars = 0;
    while (fgetc(fp) != EOF) {
        chars++;
    }

    fclose(fp);
    *out_chars = chars;
    return STATUS_SUCCESS;
}

int process_task(Task *task, char *result_buffer, size_t buffer_size) {
    if (!task || !result_buffer) return STATUS_INVALID_TASK;

    switch (task->type) {
        case TASK_PRIME: {
            int prime = is_prime(task->number);
            snprintf(result_buffer, buffer_size, "%d %s",
                     task->number, prime ? "is prime" : "is not prime");
            return STATUS_SUCCESS;
        }
        case TASK_LINE_COUNT: {
            long lines = 0;
            int rc = count_lines(task->filename, &lines);
            if (rc != STATUS_SUCCESS) {
                snprintf(result_buffer, buffer_size,
                         "%s could not be opened", task->filename);
                return rc;
            }
            snprintf(result_buffer, buffer_size,
                     "%s has %ld lines", task->filename, lines);
            return STATUS_SUCCESS;
        }
        case TASK_CHAR_COUNT: {
            long chars = 0;
            int rc = count_chars(task->filename, &chars);
            if (rc != STATUS_SUCCESS) {
                snprintf(result_buffer, buffer_size,
                         "%s could not be opened", task->filename);
                return rc;
            }
            snprintf(result_buffer, buffer_size,
                     "%s has %ld characters", task->filename, chars);
            return STATUS_SUCCESS;
        }
        default:
            return STATUS_INVALID_TASK;
    }
}