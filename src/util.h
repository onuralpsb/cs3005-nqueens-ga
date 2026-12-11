/* util.h - strict number parsing, timing, small helpers. */
#ifndef NQ_UTIL_H
#define NQ_UTIL_H

#include <stdint.h>

/* Each parser returns 0 on success and -1 on any error (empty, trailing
 * garbage, overflow, out of [min,max]). *out is untouched on error. */
int parse_long(const char *s, long min, long max, long *out);
int parse_double(const char *s, double min, double max, double *out);
int parse_u64(const char *s, uint64_t *out);

double time_now_sec(void);          /* monotonic clock                      */
void str_trim(char *s);             /* trim whitespace in place             */

#endif
