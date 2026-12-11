#define _POSIX_C_SOURCE 200809L
#include "util.h"

#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int only_space_after(const char *p)
{
    while (*p != '\0') {
        if (!isspace((unsigned char)*p)) return 0;
        p++;
    }
    return 1;
}

int parse_long(const char *s, long min, long max, long *out)
{
    char *end;
    long v;
    if (s == NULL) return -1;
    while (isspace((unsigned char)*s)) s++;
    if (*s == '\0') return -1;
    errno = 0;
    v = strtol(s, &end, 10);
    if (errno != 0 || end == s || !only_space_after(end)) return -1;
    if (v < min || v > max) return -1;
    *out = v;
    return 0;
}

int parse_double(const char *s, double min, double max, double *out)
{
    char *end;
    double v;
    if (s == NULL) return -1;
    while (isspace((unsigned char)*s)) s++;
    if (*s == '\0') return -1;
    errno = 0;
    v = strtod(s, &end);
    if (errno != 0 || end == s || !only_space_after(end)) return -1;
    if (isnan(v) || v < min || v > max) return -1;
    *out = v;
    return 0;
}

int parse_u64(const char *s, uint64_t *out)
{
    char *end;
    unsigned long long v;
    if (s == NULL) return -1;
    while (isspace((unsigned char)*s)) s++;
    if (*s == '\0' || *s == '-') return -1;   /* strtoull accepts '-' */
    errno = 0;
    v = strtoull(s, &end, 10);
    if (errno != 0 || end == s || !only_space_after(end)) return -1;
    *out = (uint64_t)v;
    return 0;
}

double time_now_sec(void)
{
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) return 0.0;
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

void str_trim(char *s)
{
    size_t len, start = 0;
    if (s == NULL) return;
    len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) s[--len] = '\0';
    while (s[start] != '\0' && isspace((unsigned char)s[start])) start++;
    if (start > 0) memmove(s, s + start, strlen(s + start) + 1);
}
