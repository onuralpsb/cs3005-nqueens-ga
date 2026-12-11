/* config.h - GA configuration defaults, validation and name tables. */
#ifndef NQ_CONFIG_H
#define NQ_CONFIG_H

#include <stddef.h>

#include "types.h"

void config_default(GAConfig *cfg);
/* 0 if every field is valid; otherwise -1 and an explanation in err. */
int config_validate(const GAConfig *cfg, char *err, size_t err_size);
/* Subset check for the random-search baseline (n, budget only). */
int config_validate_random(const GAConfig *cfg, char *err, size_t err_size);
/* N=1 trivial, N=2 and N=3 impossible, N>=4 solvable. */
int nqueens_has_solution(int n);

const char *selection_name(SelectionMethod m);
const char *mutation_name(MutationOperator m);
const char *termination_name(TerminationReason r);
int parse_selection(const char *s, SelectionMethod *out);   /* 0 ok, -1 bad */
int parse_mutation(const char *s, MutationOperator *out);

#endif
