#include "stats.h"

#include <math.h>
#include <stdlib.h>

double stats_mean(const double *v, size_t n)
{
    double s = 0.0;
    size_t i;
    if (n == 0) return 0.0;
    for (i = 0; i < n; i++) s += v[i];
    return s / (double)n;
}

double stats_sd(const double *v, size_t n)
{
    double m, s = 0.0;
    size_t i;
    if (n < 2) return 0.0;
    m = stats_mean(v, n);
    for (i = 0; i < n; i++) s += (v[i] - m) * (v[i] - m);
    return sqrt(s / (double)(n - 1));
}

static int cmp_double(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

double stats_percentile(double *v, size_t n, double p)
{
    double pos, frac;
    size_t lo;
    if (n == 0) return 0.0;
    qsort(v, n, sizeof *v, cmp_double);
    pos = p * (double)(n - 1);
    lo = (size_t)floor(pos);
    frac = pos - (double)lo;
    if (lo + 1 >= n) return v[n - 1];
    return v[lo] + frac * (v[lo + 1] - v[lo]);
}
