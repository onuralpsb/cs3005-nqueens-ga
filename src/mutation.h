/*
 * mutation.h - swap and inversion mutation (both preserve permutations).
 *
 * Probability is per offspring: with probability p the chosen operator is
 * applied exactly once to the offspring.
 *   swap:      choose two distinct positions i != j uniformly and exchange them.
 *   inversion: choose two distinct positions, let i < j be them in order, and
 *              reverse the segment genes[i..j].
 */
#ifndef NQ_MUTATION_H
#define NQ_MUTATION_H

#include "rng.h"
#include "types.h"

void mutate_swap_at(int *genes, int i, int j);
void mutate_inversion_at(int *genes, int i, int j);   /* requires i <= j */

/* Returns 1 if the offspring was mutated (and marks it unevaluated). */
int mutation_apply(Individual *ind, MutationOperator op, double prob, Rng *rng);

#endif
