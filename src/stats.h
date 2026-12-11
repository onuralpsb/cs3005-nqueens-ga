/* stats.h - descriptive statistics used by the experiment summary. */
#ifndef NQ_STATS_H
#define NQ_STATS_H

#include <stddef.h>

double stats_mean(const double *v, size_t n);
double stats_sd(const double *v, size_t n);                 /* sample SD (n-1); 0 if n<2 */
/* Sorts v in place. p in [0,1], linear interpolation between order stats. */
double stats_percentile(double *v, size_t n, double p);

#endif
