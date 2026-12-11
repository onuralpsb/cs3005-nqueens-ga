/*
 * selection.h - parent selection.
 *
 * Tournament: draw k individuals uniformly with replacement, return the one
 *   with fewest conflicts (ties: first drawn). Better individuals win more
 *   often, but a weak individual still wins whenever every drawn competitor
 *   is at least as weak, which has probability (share weaker-or-equal)^k > 0.
 *
 * Rank-based (linear ranking): sort by conflicts (best first). The member at
 *   rank r (0 = best) gets weight (size - r); P(r) = (size - r) / (size(size+1)/2).
 *   The best member is `size` times likelier than the worst, but the worst
 *   still has probability 2/(size(size+1)) > 0. Raw conflict counts are never
 *   used as roulette weights.
 */
#ifndef NQ_SELECTION_H
#define NQ_SELECTION_H

#include "rng.h"
#include "types.h"

typedef struct {
    SelectionMethod method;
    int tournament_size;
    int size;           /* population size */
    int *order;         /* rank order (rank method) */
    double *cum;        /* cumulative weights (rank method) */
} Selector;

int selector_init(Selector *sel, const GAConfig *cfg);
void selector_free(Selector *sel);
/* Must be called once per generation before selector_select (rank method). */
int selector_prepare(Selector *sel, const Population *pop);
int selector_select(const Selector *sel, const Population *pop, Rng *rng);
/* Probability of picking the member at a given rank (0 = best). */
double rank_probability(int size, int rank);

#endif
