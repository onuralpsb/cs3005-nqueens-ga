/*
 * experiment.h - batch experiment mode.
 *
 * Spec file (key = value, '#' comments):
 *   sizes = 4,8,16,32                 board sizes
 *   budget = 4:2000,8:20000,...       evaluation budget per size (same for all methods)
 *   repetitions = 10                  independent runs per (method, size)
 *   base_seed = 1000                  seed rule: seed_i = base_seed + i, i = 0..repetitions-1
 *   seeds = 11,22,33                  (optional) explicit list; overrides rule + repetitions
 *   population = 100, tournament_size = 3, crossover = 0.9, elite = 2,
 *   max_generations = 100000000       settings shared by all GA configurations
 *   config A = tournament swap 0.10   named GA configuration: selection mutation pm
 *   random_baseline = yes             also run random search with identical seeds/budgets
 *   output = results/raw.csv          raw per-run results; summary goes to <output>_summary.csv
 */
#ifndef NQ_EXPERIMENT_H
#define NQ_EXPERIMENT_H

#include <stdio.h>

#include "types.h"

#define EXP_MAX_SIZES 16
#define EXP_MAX_CONFIGS 16

typedef struct {
    char name[24];
    SelectionMethod selection;
    MutationOperator mutation;
    double mutation_prob;
} NamedConfig;

typedef struct {
    int sizes[EXP_MAX_SIZES];
    long budgets[EXP_MAX_SIZES];
    int size_count;
    int repetitions;
    uint64_t base_seed;
    uint64_t *seeds;            /* heap; length repetitions */
    int explicit_seeds;
    NamedConfig configs[EXP_MAX_CONFIGS];
    int config_count;
    int population;
    int tournament_size;
    double crossover_prob;
    int elite;
    long max_generations;
    int random_baseline;
    char output[256];
    char summary[256];
} ExperimentSpec;

void experiment_spec_init(ExperimentSpec *spec);
void experiment_spec_free(ExperimentSpec *spec);
/* Fills defaults, fills seeds from the rule if needed. 0 ok / -1 with err. */
int experiment_load(const char *path, ExperimentSpec *spec, char *err, size_t err_size);
int experiment_finalize_spec(ExperimentSpec *spec, char *err, size_t err_size);
/* Runs everything, writes raw + summary CSV, prints progress/summary to `out`. */
int experiment_run(const ExperimentSpec *spec, FILE *out, char *err, size_t err_size);

#endif
