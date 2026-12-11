/*
 * crossover.h - Order Crossover (OX) for permutations.
 *
 * Worked example (n = 8, cuts a = 2, b = 4, inclusive):
 *   p1 = [3 5 0 2 7 1 6 4]      p2 = [2 6 4 0 1 7 3 5]
 *   child1 keeps p1[2..4] = [0 2 7] at positions 2..4:
 *          [_ _ 0 2 7 _ _ _]
 *   Read p2 starting after b (position 5) and wrapping: 7 3 5 2 6 4 0 1.
 *   Skip genes already present (7, 2, 0) -> 3 5 6 4 1, written into the free
 *   positions starting at position b+1 and wrapping:
 *          child1 = [4 1 0 2 7 3 5 6]
 *   child2 is built symmetrically with the parents swapped:
 *          child2 = [2 7 4 0 1 6 3 5]
 * Both children are permutations by construction.
 */
#ifndef NQ_CROSSOVER_H
#define NQ_CROSSOVER_H

#include "rng.h"
#include "types.h"

/* Deterministic OX with explicit inclusive cut points 0 <= a <= b < n. */
void order_crossover_cuts(const int *p1, const int *p2, int *c1, int *c2,
                          int n, int a, int b);

/* With probability `prob` apply OX with random cuts; otherwise copy the
 * parents. Children are deep copies (never alias the parents). The random
 * number for the probability test is always drawn so the stream does not
 * depend on the outcome. Children are marked unevaluated. */
void crossover_apply(const Individual *p1, const Individual *p2,
                     Individual *c1, Individual *c2, double prob, Rng *rng);

#endif
