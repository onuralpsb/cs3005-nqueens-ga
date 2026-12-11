/* individual.h - chromosome and population storage, fitness (conflicts). */
#ifndef NQ_INDIVIDUAL_H
#define NQ_INDIVIDUAL_H

#include "rng.h"
#include "types.h"

/* Allocate n genes (identity permutation, conflicts = -1). 0 on success. */
int individual_init(Individual *ind, int n);
void individual_free(Individual *ind);
/* Deep copy; dst must already be initialised with the same n. */
void individual_copy(Individual *dst, const Individual *src);
/* Fisher-Yates shuffle of the identity permutation. */
void individual_shuffle(Individual *ind, Rng *rng);
/* Primary objective: number of diagonal-conflicting pairs i<j. */
int count_conflicts(const int *genes, int n);
void individual_evaluate(Individual *ind);

int population_init(Population *pop, int size, int n);
void population_free(Population *pop);
/* order[k] = index of the k-th best member (ties broken by index). */
int population_rank_order(const Population *pop, int *order);

#endif
