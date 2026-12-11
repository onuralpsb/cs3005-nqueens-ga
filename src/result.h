/* result.h - run results, candidate evaluation with budget, reporting. */
#ifndef NQ_RESULT_H
#define NQ_RESULT_H

#include <stdio.h>

#include "types.h"

typedef enum { EVAL_OK = 0, EVAL_SOLUTION, EVAL_BUDGET, EVAL_ERROR } EvalStatus;

void run_result_init(RunResult *r);
/* Copies cfg, allocates best_genes. 0 on success. */
int run_result_prepare(RunResult *r, const GAConfig *cfg, const char *algorithm);
void run_result_free(RunResult *r);
int run_result_log_append(RunResult *r, const GenerationStat *stat);

/* Evaluate one candidate: enforces the evaluation budget (EVAL_BUDGET means
 * it was NOT evaluated), tracks the best chromosome, and validates any
 * zero-conflict candidate with the independent validator. */
EvalStatus result_evaluate(RunResult *r, Individual *ind);

/* Final re-validation of a claimed solution; sets elapsed time. */
void result_finalize(RunResult *r, double elapsed_sec);

void result_print(const RunResult *r, FILE *out);
void print_board(const int *genes, int n, FILE *out);

#endif
