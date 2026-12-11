#include "config.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#define ERR(...) \
    do { if (err != NULL && err_size > 0) snprintf(err, err_size, __VA_ARGS__); return -1; } while (0)

void config_default(GAConfig *cfg)
{
    cfg->n = 8;
    cfg->population_size = 100;
    cfg->max_generations = 1000;
    cfg->max_evaluations = 100000;
    cfg->selection = SEL_TOURNAMENT;
    cfg->tournament_size = 3;
    cfg->crossover_prob = 0.9;
    cfg->mutation_op = MUT_SWAP;
    cfg->mutation_prob = 0.10;
    cfg->elite_count = 2;
    cfg->seed = 42;
}

static int check_n(int n, char *err, size_t err_size)
{
    if (n < 1) ERR("board size must be positive (got %d)", n);
    if (n > NQ_MAX_N) ERR("board size %d exceeds the supported maximum %d", n, NQ_MAX_N);
    return 0;
}

int config_validate_random(const GAConfig *cfg, char *err, size_t err_size)
{
    if (check_n(cfg->n, err, err_size) != 0) return -1;
    if (cfg->max_evaluations < 1) ERR("evaluation budget must be at least 1");
    return 0;
}

int config_validate(const GAConfig *cfg, char *err, size_t err_size)
{
    if (config_validate_random(cfg, err, err_size) != 0) return -1;
    if (cfg->population_size < 2 || cfg->population_size > NQ_MAX_POPULATION)
        ERR("population size must be in 2..%d (got %d)", NQ_MAX_POPULATION, cfg->population_size);
    if (cfg->max_generations < 0) ERR("maximum generations must be >= 0");
    if (cfg->selection != SEL_TOURNAMENT && cfg->selection != SEL_RANK) ERR("unknown selection method");
    if (cfg->selection == SEL_TOURNAMENT &&
        (cfg->tournament_size < 1 || cfg->tournament_size > cfg->population_size))
        ERR("tournament size must be in 1..population size (got %d)", cfg->tournament_size);
    if (isnan(cfg->crossover_prob) || cfg->crossover_prob < 0.0 || cfg->crossover_prob > 1.0)
        ERR("crossover probability must be in [0,1]");
    if (cfg->mutation_op != MUT_SWAP && cfg->mutation_op != MUT_INVERSION) ERR("unknown mutation operator");
    if (isnan(cfg->mutation_prob) || cfg->mutation_prob < 0.0 || cfg->mutation_prob > 1.0)
        ERR("mutation probability must be in [0,1]");
    if (cfg->elite_count < 0 || cfg->elite_count >= cfg->population_size)
        ERR("elite count must satisfy 0 <= elite < population size (got %d)", cfg->elite_count);
    return 0;
}

int nqueens_has_solution(int n)
{
    return n == 1 || n >= 4;
}

const char *selection_name(SelectionMethod m)
{
    return m == SEL_RANK ? "rank" : "tournament";
}

const char *mutation_name(MutationOperator m)
{
    return m == MUT_INVERSION ? "inversion" : "swap";
}

const char *termination_name(TerminationReason r)
{
    switch (r) {
    case TERM_SOLUTION_FOUND:  return "solution_found";
    case TERM_MAX_GENERATIONS: return "max_generations";
    case TERM_MAX_EVALUATIONS: return "max_evaluations";
    case TERM_IMPOSSIBLE:      return "no_solution_exists";
    case TERM_INVALID_CONFIG:  return "invalid_config";
    case TERM_INTERNAL_ERROR:  return "internal_error";
    default:                   return "not_run";
    }
}

int parse_selection(const char *s, SelectionMethod *out)
{
    if (strcasecmp(s, "tournament") == 0) { *out = SEL_TOURNAMENT; return 0; }
    if (strcasecmp(s, "rank") == 0)       { *out = SEL_RANK; return 0; }
    return -1;
}

int parse_mutation(const char *s, MutationOperator *out)
{
    if (strcasecmp(s, "swap") == 0)      { *out = MUT_SWAP; return 0; }
    if (strcasecmp(s, "inversion") == 0) { *out = MUT_INVERSION; return 0; }
    return -1;
}
