#include "result.h"

#include <stdlib.h>
#include <string.h>

#include "config.h"
#include "individual.h"
#include "validator.h"

void run_result_init(RunResult *r)
{
    memset(r, 0, sizeof *r);
    r->best_conflicts = -1;
    r->reason = TERM_NOT_RUN;
}

int run_result_prepare(RunResult *r, const GAConfig *cfg, const char *algorithm)
{
    run_result_init(r);
    r->config = *cfg;
    strncpy(r->algorithm, algorithm, sizeof r->algorithm - 1);
    r->best_genes = calloc((size_t)(cfg->n > 0 ? cfg->n : 1), sizeof *r->best_genes);
    return r->best_genes == NULL ? -1 : 0;
}

void run_result_free(RunResult *r)
{
    free(r->best_genes);
    free(r->log);
    r->best_genes = NULL;
    r->log = NULL;
    r->log_count = r->log_cap = 0;
}

int run_result_log_append(RunResult *r, const GenerationStat *stat)
{
    if (r->log_count == r->log_cap) {
        size_t cap = r->log_cap ? r->log_cap * 2 : 64;
        GenerationStat *tmp = realloc(r->log, cap * sizeof *tmp);
        if (tmp == NULL) return -1;
        r->log = tmp;
        r->log_cap = cap;
    }
    r->log[r->log_count++] = *stat;
    return 0;
}

EvalStatus result_evaluate(RunResult *r, Individual *ind)
{
    char msg[96];

    if (r->evaluations >= r->config.max_evaluations) return EVAL_BUDGET;
    individual_evaluate(ind);
    r->evaluations++;
    if (r->best_conflicts < 0 || ind->conflicts < r->best_conflicts) {
        memcpy(r->best_genes, ind->genes, (size_t)ind->n * sizeof *ind->genes);
        r->best_conflicts = ind->conflicts;
    }
    if (ind->conflicts == 0) {
        if (validate_solution(ind->genes, ind->n, msg, sizeof msg) == VAL_OK) {
            r->found = 1;
            r->validated = 1;
            r->reason = TERM_SOLUTION_FOUND;
            return EVAL_SOLUTION;
        }
        r->reason = TERM_INTERNAL_ERROR;
        snprintf(r->message, sizeof r->message,
                 "zero conflicts reported but validator rejected: %s", msg);
        return EVAL_ERROR;
    }
    return EVAL_OK;
}

void result_finalize(RunResult *r, double elapsed_sec)
{
    r->elapsed_sec = elapsed_sec;
    if (r->found) {
        char msg[96];
        if (validate_solution(r->best_genes, r->config.n, msg, sizeof msg) == VAL_OK) {
            r->validated = 1;
        } else {
            r->found = 0;
            r->validated = 0;
            r->reason = TERM_INTERNAL_ERROR;
            snprintf(r->message, sizeof r->message, "final validation failed: %s", msg);
        }
    }
}

void print_board(const int *genes, int n, FILE *out)
{
    int row, col;
    if (n <= 32) {
        for (row = 0; row < n; row++) {
            fputs("  ", out);
            for (col = 0; col < n; col++) fputs(genes[col] == row ? "Q " : ". ", out);
            fputc('\n', out);
        }
    }
    fputs("  coordinates (column,row): ", out);
    for (col = 0; col < n; col++) fprintf(out, "(%d,%d)%s", col, genes[col], col + 1 < n ? " " : "");
    fputc('\n', out);
}

void result_print(const RunResult *r, FILE *out)
{
    const GAConfig *c = &r->config;
    int i;

    fprintf(out, "=== %s run: N=%d, seed=%llu ===\n", r->algorithm, c->n,
            (unsigned long long)c->seed);
    if (strcmp(r->algorithm, "GA") == 0)
        fprintf(out, "Config: pop=%d, max_gen=%ld, max_evals=%ld, selection=%s(k=%d), "
                     "pc=%.3f, mutation=%s pm=%.3f, elite=%d\n",
                c->population_size, c->max_generations, c->max_evaluations,
                selection_name(c->selection), c->tournament_size, c->crossover_prob,
                mutation_name(c->mutation_op), c->mutation_prob, c->elite_count);
    else
        fprintf(out, "Config: max_evals=%ld\n", c->max_evaluations);

    if (r->reason == TERM_IMPOSSIBLE || r->reason == TERM_INVALID_CONFIG ||
        r->reason == TERM_INTERNAL_ERROR) {
        fprintf(out, "Outcome: %s - %s\n", termination_name(r->reason), r->message);
        return;
    }
    if (r->found && r->validated)
        fprintf(out, "Outcome: SOLUTION FOUND (checked by the independent validator)\n");
    else
        fprintf(out, "Outcome: UNSUCCESSFUL SEARCH under the specified limits. "
                     "This does not prove that no solution exists.\n");
    fprintf(out, "Termination reason: %s\n", termination_name(r->reason));
    fprintf(out, "Best conflict count: %d\n", r->best_conflicts);
    fprintf(out, "Generations completed (index of last generation): %ld\n", r->generations);
    fprintf(out, "Fitness evaluations: %ld\n", r->evaluations);
    fprintf(out, "Elapsed time: %.6f s\n", r->elapsed_sec);
    fputs("Best chromosome (board[column] = row): [", out);
    for (i = 0; i < c->n && r->best_genes != NULL; i++)
        fprintf(out, "%d%s", r->best_genes[i], i + 1 < c->n ? ", " : "");
    fputs("]\n", out);
    if (r->best_genes != NULL) print_board(r->best_genes, c->n, out);
}
