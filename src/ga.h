/*
 * ga.h - generational GA with elitism.
 *
 * Generation 0 is the random initial population. Each following generation
 * keeps the `elite_count` best individuals and fills the rest with offspring
 * (selection -> OX -> mutation). Every offspring costs exactly one fitness
 * evaluation; elites keep their cached fitness and cost nothing. For an odd
 * number of free slots the last pair contributes only its first child (the
 * second child is discarded unevaluated).
 *
 * RunResult.generations is the index of the generation in which the search
 * ended (0 = initial population). A generation interrupted by a solution or
 * the budget is logged with statistics over the members built so far.
 *
 * Returns 0 if the run executed (successful or not, including the
 * "no solution exists" answers for N = 2, 3) and -1 for an invalid
 * configuration or allocation failure (details in res->message).
 */
#ifndef NQ_GA_H
#define NQ_GA_H

#include "types.h"

int ga_run(const GAConfig *cfg, RunResult *res);
int random_search_run(const GAConfig *cfg, RunResult *res);

#endif
