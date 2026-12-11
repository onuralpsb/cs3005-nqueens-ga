/*
 * rng.h - xoshiro256** generator seeded through splitmix64.
 * We use our own generator (not rand()) so that a given seed produces the
 * same sequence on every platform and library version.
 */
#ifndef NQ_RNG_H
#define NQ_RNG_H

#include <stdint.h>

typedef struct { uint64_t s[4]; } Rng;

void rng_seed(Rng *r, uint64_t seed);
uint64_t rng_next(Rng *r);
int rng_int(Rng *r, int n);         /* uniform in [0, n), n > 0, unbiased   */
double rng_double(Rng *r);          /* uniform in [0, 1)                    */

#endif
