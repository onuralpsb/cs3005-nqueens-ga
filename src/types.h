/*
 * types.h - shared types and constants for the N-Queens GA platform.
 *
 * Representation: board[column] = row, a permutation of 0..N-1.
 */
#ifndef NQ_TYPES_H
#define NQ_TYPES_H

#include <stddef.h>
#include <stdint.h>

#define NQ_MAX_N 200            /* largest supported board size            */
#define NQ_MAX_POPULATION 100000

typedef enum { SEL_TOURNAMENT = 0, SEL_RANK = 1 } SelectionMethod;
typedef enum { MUT_SWAP = 0, MUT_INVERSION = 1 } MutationOperator;

typedef enum {
    TERM_NOT_RUN = 0,
    TERM_SOLUTION_FOUND,
    TERM_MAX_GENERATIONS,
    TERM_MAX_EVALUATIONS,
    TERM_IMPOSSIBLE,        /* N = 2 or 3: no solution exists            */
    TERM_INVALID_CONFIG,
    TERM_INTERNAL_ERROR
} TerminationReason;

/* GA configuration (also reused by the random-search baseline). */
typedef struct {
    int n;                      /* board size                              */
    int population_size;
    long max_generations;       /* offspring generations after generation 0 */
    long max_evaluations;       /* fitness-evaluation budget               */
    SelectionMethod selection;
    int tournament_size;        /* used by tournament selection            */
    double crossover_prob;      /* per mating pair                         */
    MutationOperator mutation_op;
    double mutation_prob;       /* per offspring                           */
    int elite_count;
    uint64_t seed;
} GAConfig;

/* One chromosome. genes is heap memory owned exclusively by this struct. */
typedef struct {
    int *genes;
    int n;
    int conflicts;              /* -1 = not evaluated                      */
} Individual;

typedef struct {
    Individual *members;
    int size;
} Population;

typedef struct {
    long generation;
    int best_conflicts;
    double avg_conflicts;
    int worst_conflicts;
    long cumulative_evaluations;
} GenerationStat;

typedef struct {
    GAConfig config;
    char algorithm[16];         /* "GA" or "RANDOM"                        */
    int found;                  /* validated solution found                */
    int validated;
    TerminationReason reason;
    int *best_genes;            /* best chromosome seen (n entries)        */
    int best_conflicts;         /* -1 if nothing evaluated                 */
    long generations;           /* generation index at which search ended  */
    long evaluations;
    double elapsed_sec;
    char message[160];
    GenerationStat *log;
    size_t log_count;
    size_t log_cap;
} RunResult;

#endif
