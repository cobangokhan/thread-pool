#include "utils.h"
#include <string.h>

double timespec_to_ms(struct timespec start, struct timespec end) {
    double start_ms = start.tv_sec * 1000.0 + start.tv_nsec / 1.0e6;
    double end_ms   = end.tv_sec   * 1000.0 + end.tv_nsec   / 1.0e6;
    return end_ms - start_ms;
}

void trim_newline(char *str) {
    if (!str) return;
    size_t len = strlen(str);
    while (len > 0 && (str[len - 1] == '\n' || str[len - 1] == '\r')) {
        str[--len] = '\0';
    }
}