/*
 * test_main.c - correctness tests. Output is a Markdown table:
 *   | ID | Test | Expected | Actual | Result |
 * Run from the project root (tests read the files in tests/data/).
 */
#define _POSIX_C_SOURCE 200809L
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"
#include "crossover.h"
#include "experiment.h"
#include "ga.h"
#include "individual.h"
#include "logger.h"
#include "mutation.h"
#include "result.h"
#include "rng.h"
#include "selection.h"
#include "stats.h"
#include "util.h"
#include "validator.h"

static int g_total = 0, g_failed = 0;

static void record(const char *id, const char *desc, const char *expected, int pass,
                   const char *fmt, ...)
{
    char actual[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(actual, sizeof actual, fmt, ap);
    va_end(ap);
    g_total++;
    if (!pass) g_failed++;
    printf("| %s | %s | %s | %s | %s |\n", id, desc, expected, actual, pass ? "PASS" : "**FAIL**");
}

static int is_perm(const int *g, int n) { return validate_permutation(g, n, NULL, 0) == VAL_OK; }

static int same(const int *a, const int *b, int n) { return memcmp(a, b, (size_t)n * sizeof *a) == 0; }

/* Compare log rows field by field (memcmp would also compare struct padding). */
static int logs_equal(const RunResult *a, const RunResult *b, size_t rows)
{
    size_t i;
    for (i = 0; i < rows; i++) {
        const GenerationStat *x = &a->log[i], *y = &b->log[i];
        if (x->generation != y->generation || x->best_conflicts != y->best_conflicts ||
            x->avg_conflicts != y->avg_conflicts || x->worst_conflicts != y->worst_conflicts ||
            x->cumulative_evaluations != y->cumulative_evaluations) return 0;
    }
    return 1;
}

/* ---------------------------------------------------------------- */

static void test_validator_and_fitness(void)
{
    int ok4[] = {1, 3, 0, 2}, diag[] = {0, 1, 2, 3}, two[] = {0, 2, 1, 3};
    int dup[] = {0, 0, 1, 2}, range_hi[] = {0, 1, 2, 4}, range_lo[] = {0, -1, 2, 3};
    char msg[128];

    record("TC01", "Known valid chromosome [1,3,0,2], N=4", "validator OK, conflicts 0",
           validate_solution(ok4, 4, msg, sizeof msg) == VAL_OK && count_conflicts(ok4, 4) == 0,
           "validator=%d conflicts=%d", validate_solution(ok4, 4, NULL, 0), count_conflicts(ok4, 4));
    record("TC02", "Main diagonal [0,1,2,3] (all 6 pairs conflict)", "6 conflicts; validator rejects (diagonal)",
           count_conflicts(diag, 4) == 6 && validate_solution(diag, 4, msg, sizeof msg) == VAL_DIAGONAL_CONFLICT,
           "conflicts=%d code=%d", count_conflicts(diag, 4), validate_solution(diag, 4, NULL, 0));
    record("TC03", "Hand-counted [0,2,1,3]: pairs (0,3) and (1,2) conflict", "2 conflicts",
           count_conflicts(two, 4) == 2, "conflicts=%d", count_conflicts(two, 4));
    record("TC04", "Duplicate row value [0,0,1,2]", "VAL_DUPLICATE",
           validate_solution(dup, 4, msg, sizeof msg) == VAL_DUPLICATE, "code=%d (%s)",
           validate_solution(dup, 4, msg, sizeof msg), msg);
    record("TC05", "Out-of-range rows [0,1,2,4] and [0,-1,2,3]; also N=0 and N=201", "VAL_OUT_OF_RANGE x2, VAL_BAD_SIZE x2",
           validate_solution(range_hi, 4, NULL, 0) == VAL_OUT_OF_RANGE &&
           validate_solution(range_lo, 4, NULL, 0) == VAL_OUT_OF_RANGE &&
           validate_solution(ok4, 0, NULL, 0) == VAL_BAD_SIZE &&
           validate_solution(ok4, NQ_MAX_N + 1, NULL, 0) == VAL_BAD_SIZE,
           "%d %d %d %d", validate_solution(range_hi, 4, NULL, 0), validate_solution(range_lo, 4, NULL, 0),
           validate_solution(ok4, 0, NULL, 0), validate_solution(ok4, NQ_MAX_N + 1, NULL, 0));
}

static void test_initialisation_and_copy(void)
{
    static const int sizes[] = {1, 2, 4, 8, 16, 32, 100, NQ_MAX_N};
    Rng rng;
    int bad = 0, trials = 0, s, t;
    Individual a, b;

    rng_seed(&rng, 123);
    for (s = 0; s < (int)(sizeof sizes / sizeof *sizes); s++) {
        Individual ind;
        individual_init(&ind, sizes[s]);
        for (t = 0; t < 2000; t++) {
            individual_shuffle(&ind, &rng);
            trials++;
            if (!is_perm(ind.genes, ind.n)) bad++;
        }
        individual_free(&ind);
    }
    record("TC06", "Initialisation always yields permutations (2000 shuffles x 8 sizes incl. N=1 and N=200)",
           "0 invalid", bad == 0, "%d invalid of %d", bad, trials);

    individual_init(&a, 8);
    individual_init(&b, 8);
    individual_shuffle(&a, &rng);
    individual_evaluate(&a);
    individual_copy(&b, &a);
    {
        int before = a.genes[0];
        b.genes[0] = 99;
        record("TC07", "Deep copy: changing the copy does not change the original",
               "distinct buffers, original intact",
               a.genes != b.genes && a.genes[0] == before && b.conflicts == a.conflicts,
               "same_ptr=%d orig[0]=%d (was %d)", a.genes == b.genes, a.genes[0], before);
    }
    individual_free(&a);
    individual_free(&b);
}

static void test_crossover(void)
{
    int p1[] = {3, 5, 0, 2, 7, 1, 6, 4}, p2[] = {2, 6, 4, 0, 1, 7, 3, 5};
    int c1[8], c2[8];
    int e1[] = {4, 1, 0, 2, 7, 3, 5, 6}, e2[] = {2, 7, 4, 0, 1, 6, 3, 5};
    Rng rng;
    int trials = 0, bad = 0, t, n;
    Individual pa, pb, ca, cb;

    order_crossover_cuts(p1, p2, c1, c2, 8, 2, 4);
    record("TC08", "OX worked example (cuts 2..4), hand-computed in crossover.h",
           "child1=[4 1 0 2 7 3 5 6], child2=[2 7 4 0 1 6 3 5]",
           same(c1, e1, 8) && same(c2, e2, 8),
           "child1=[%d %d %d %d %d %d %d %d]", c1[0], c1[1], c1[2], c1[3], c1[4], c1[5], c1[6], c1[7]);

    rng_seed(&rng, 99);
    for (n = 2; n <= 64; n += (n < 16 ? 1 : 16)) {
        individual_init(&pa, n); individual_init(&pb, n);
        individual_init(&ca, n); individual_init(&cb, n);
        for (t = 0; t < 3000; t++) {
            individual_shuffle(&pa, &rng);
            individual_shuffle(&pb, &rng);
            crossover_apply(&pa, &pb, &ca, &cb, 1.0, &rng);
            trials++;
            if (!is_perm(ca.genes, n) || !is_perm(cb.genes, n)) bad++;
        }
        individual_free(&pa); individual_free(&pb); individual_free(&ca); individual_free(&cb);
    }
    record("TC09", "Crossover (p=1) always yields permutations without missing/duplicate rows (random parents, many N)",
           "0 invalid children", bad == 0, "%d invalid of %d crossovers", bad, trials);

    individual_init(&pa, 10); individual_init(&pb, 10);
    individual_init(&ca, 10); individual_init(&cb, 10);
    bad = 0;
    for (t = 0; t < 1000; t++) {
        int saved[10];
        individual_shuffle(&pa, &rng);
        individual_shuffle(&pb, &rng);
        crossover_apply(&pa, &pb, &ca, &cb, 0.0, &rng);
        if (!same(ca.genes, pa.genes, 10) || !same(cb.genes, pb.genes, 10) ||
            ca.genes == pa.genes || cb.genes == pb.genes) bad++;
        memcpy(saved, pa.genes, sizeof saved);
        ca.genes[0] = -7;           /* modifying the child must not touch the parent */
        if (!same(saved, pa.genes, 10)) bad++;
    }
    record("TC10", "Crossover probability 0: children equal parents, own memory, parent unaffected by child edits",
           "0 violations in 1000 trials", bad == 0, "%d violations", bad);
    individual_free(&pa); individual_free(&pb); individual_free(&ca); individual_free(&cb);
}

static void test_mutation(void)
{
    int g1[] = {0, 1, 2, 3, 4, 5}, g2[] = {0, 1, 2, 3, 4, 5};
    int w1[] = {0, 4, 2, 3, 1, 5}, w2[] = {0, 4, 3, 2, 1, 5};
    Rng rng;
    Individual ind;
    int t, bad = 0, n;

    mutate_swap_at(g1, 1, 4);
    mutate_inversion_at(g2, 1, 4);
    record("TC11", "Mutation hand examples on [0..5]: swap(1,4), inversion(1..4)",
           "[0 4 2 3 1 5] and [0 4 3 2 1 5]", same(g1, w1, 6) && same(g2, w2, 6),
           "swap=[%d %d %d %d %d %d]", g1[0], g1[1], g1[2], g1[3], g1[4], g1[5]);

    rng_seed(&rng, 5);
    for (n = 2; n <= 50; n += 4) {
        individual_init(&ind, n);
        for (t = 0; t < 3000; t++) {
            individual_shuffle(&ind, &rng);
            mutation_apply(&ind, (t & 1) ? MUT_SWAP : MUT_INVERSION, 1.0, &rng);
            if (!is_perm(ind.genes, n)) bad++;
        }
        individual_free(&ind);
    }
    record("TC12", "Swap and inversion mutation (p=1) preserve permutation validity (many random cases)",
           "0 invalid", bad == 0, "%d invalid", bad);

    individual_init(&ind, 12);
    bad = 0;
    for (t = 0; t < 2000; t++) {
        int saved[12];
        individual_shuffle(&ind, &rng);
        memcpy(saved, ind.genes, sizeof saved);
        if (mutation_apply(&ind, (t & 1) ? MUT_SWAP : MUT_INVERSION, 0.0, &rng) != 0) bad++;
        if (!same(saved, ind.genes, 12)) bad++;
    }
    record("TC13", "Mutation probability 0 never changes a chromosome", "0 violations in 2000 trials",
           bad == 0, "%d violations", bad);

    bad = 0;
    for (t = 0; t < 2000; t++) {
        int saved[12];
        individual_shuffle(&ind, &rng);
        memcpy(saved, ind.genes, sizeof saved);
        if (mutation_apply(&ind, (t & 1) ? MUT_SWAP : MUT_INVERSION, 1.0, &rng) != 1) bad++;
        if (same(saved, ind.genes, 12)) bad++;
    }
    record("TC14", "Mutation probability 1 always mutates (changes) the chromosome", "0 violations in 2000 trials",
           bad == 0, "%d violations", bad);
    individual_free(&ind);
}

static void test_selection(void)
{
    GAConfig cfg;
    Population pop;
    Selector sel;
    Rng rng;
    int i, counts[10];
    double psum = 0.0;

    config_default(&cfg);
    cfg.population_size = 10;
    population_init(&pop, 10, 8);
    for (i = 0; i < 10; i++) pop.members[i].conflicts = i;      /* member i has i conflicts */
    rng_seed(&rng, 77);

    cfg.selection = SEL_TOURNAMENT;
    cfg.tournament_size = 3;
    selector_init(&sel, &cfg);
    memset(counts, 0, sizeof counts);
    for (i = 0; i < 100000; i++) counts[selector_select(&sel, &pop, &rng)]++;
    record("TC15", "Tournament (k=3) favours fewer conflicts but still picks the worst sometimes (10 members, 100000 picks)",
           "count[best] > count[worst] > 0 (theory: 27.1% vs 0.1%)",
           counts[0] > counts[9] && counts[9] > 0 && counts[0] > 25000 && counts[0] < 29000,
           "best=%d worst=%d", counts[0], counts[9]);
    selector_free(&sel);

    cfg.selection = SEL_RANK;
    selector_init(&sel, &cfg);
    selector_prepare(&sel, &pop);
    memset(counts, 0, sizeof counts);
    for (i = 0; i < 110000; i++) counts[selector_select(&sel, &pop, &rng)]++;
    for (i = 0; i < 10; i++) psum += rank_probability(10, i);
    record("TC16", "Rank selection: P(rank r)=(N-r)/55; probabilities sum to 1; best ~18.2%, worst ~1.8% (110000 picks)",
           "sum=1, best~20000, worst~2000",
           psum > 0.999999 && psum < 1.000001 && counts[0] > 19000 && counts[0] < 21000 &&
           counts[9] > 1500 && counts[9] < 2500,
           "sum=%.6f best=%d worst=%d", psum, counts[0], counts[9]);
    selector_free(&sel);
    population_free(&pop);
}

static void test_config(void)
{
    GAConfig base, c;
    char err[160];
    struct { const char *name; int bad; } cases[16];
    int count = 0, rejected = 0, i;

    config_default(&base);
    record("TC17", "Default configuration is valid", "accepted", config_validate(&base, err, sizeof err) == 0, "%s", "accepted");

    #define CASE(label, stmt) c = base; stmt; cases[count].name = label; \
        cases[count].bad = (config_validate(&c, err, sizeof err) != 0); count++
    CASE("N=0", c.n = 0);
    CASE("N=-5", c.n = -5);
    CASE("N=201", c.n = NQ_MAX_N + 1);
    CASE("pop=1", c.population_size = 1);
    CASE("max_gen=-1", c.max_generations = -1);
    CASE("max_evals=0", c.max_evaluations = 0);
    CASE("k=0", c.tournament_size = 0);
    CASE("k>pop", c.tournament_size = c.population_size + 1);
    CASE("pc=-0.1", c.crossover_prob = -0.1);
    CASE("pc=1.5", c.crossover_prob = 1.5);
    CASE("pm=2", c.mutation_prob = 2.0);
    CASE("pm=NaN", c.mutation_prob = 0.0 / 0.0);
    CASE("elite=-1", c.elite_count = -1);
    CASE("elite=pop", c.elite_count = c.population_size);
    #undef CASE
    for (i = 0; i < count; i++) rejected += cases[i].bad;
    record("TC18", "Invalid parameters are rejected (N=0,-5,201; pop=1; gens<0; evals=0; k=0; k>pop; pc,pm out of range or NaN; elite<0; elite>=pop)",
           "all 14 rejected", rejected == count, "%d of %d rejected", rejected, count);
    for (i = 0; i < count; i++)
        if (!cases[i].bad) printf("<!-- not rejected: %s -->\n", cases[i].name);
}

static void test_special_n(void)
{
    GAConfig cfg;
    RunResult r;
    int rc2, rc3, rc1, rc0;

    config_default(&cfg);
    cfg.n = 2; rc2 = ga_run(&cfg, &r);
    record("TC19", "N=2 has no solution: clear response, nothing searched", "found=0, reason=no_solution_exists, 0 evals",
           rc2 == 0 && !r.found && r.reason == TERM_IMPOSSIBLE && r.evaluations == 0,
           "found=%d reason=%s evals=%ld", r.found, termination_name(r.reason), r.evaluations);
    run_result_free(&r);
    cfg.n = 3; rc3 = random_search_run(&cfg, &r);
    record("TC20", "N=3 (random baseline) has no solution: same clear response", "found=0, reason=no_solution_exists",
           rc3 == 0 && !r.found && r.reason == TERM_IMPOSSIBLE, "found=%d reason=%s", r.found, termination_name(r.reason));
    run_result_free(&r);
    cfg.n = 1; rc1 = ga_run(&cfg, &r);
    record("TC21", "N=1 trivial solution [0]", "found, validated, board [0]",
           rc1 == 0 && r.found && r.validated && r.best_genes[0] == 0, "found=%d validated=%d board[0]=%d",
           r.found, r.validated, r.best_genes[0]);
    run_result_free(&r);
    cfg.n = 0; rc0 = ga_run(&cfg, &r);
    record("TC22", "N=0 (non-positive) is invalid input", "returns error, reason=invalid_config",
           rc0 != 0 && r.reason == TERM_INVALID_CONFIG, "rc=%d reason=%s msg='%s'", rc0, termination_name(r.reason), r.message);
    run_result_free(&r);
}

static void test_runs(void)
{
    GAConfig cfg;
    RunResult r, r2;
    FILE *tmp;
    char buf[1024];
    size_t got;
    int t, found = 0, validated_ok = 1, monotone = 1;
    size_t i;

    /* odd population */
    config_default(&cfg);
    cfg.n = 16; cfg.population_size = 7; cfg.elite_count = 2; cfg.max_generations = 3;
    cfg.max_evaluations = 100000; cfg.seed = 3;
    ga_run(&cfg, &r);
    record("TC23", "Odd population (7, elite 2, 3 generations): 7 + 3*(7-2) = 22 evaluations",
           "evals=22, generations=3, reason=max_generations",
           r.evaluations == 22 && r.generations == 3 && r.reason == TERM_MAX_GENERATIONS,
           "evals=%ld gens=%ld reason=%s", r.evaluations, r.generations, termination_name(r.reason));
    run_result_free(&r);

    /* elitism: best conflict count never gets worse when elite >= 1 */
    config_default(&cfg);
    cfg.n = 16; cfg.elite_count = 2; cfg.max_generations = 300; cfg.max_evaluations = 1000000; cfg.seed = 11;
    cfg.mutation_prob = 0.5;
    ga_run(&cfg, &r);
    for (i = 1; i < r.log_count; i++)
        if (r.log[i].best_conflicts > r.log[i - 1].best_conflicts) monotone = 0;
    record("TC24", "Elitism (elite=2, high mutation): best conflicts per generation never increases",
           "non-increasing over all logged generations", monotone && r.log_count > 5, "rows=%zu monotone=%d", r.log_count, monotone);
    run_result_free(&r);

    /* reproducibility */
    config_default(&cfg);
    cfg.n = 16; cfg.max_evaluations = 30000; cfg.seed = 2024;
    ga_run(&cfg, &r);
    ga_run(&cfg, &r2);
    {
        int identical = r.evaluations == r2.evaluations && r.generations == r2.generations &&
                        r.best_conflicts == r2.best_conflicts && r.found == r2.found &&
                        r.log_count == r2.log_count && same(r.best_genes, r2.best_genes, 16) &&
                        logs_equal(&r, &r2, r.log_count);
        record("TC25", "Same seed + same configuration reproduces the search (log, evaluations, best chromosome)",
               "identical", identical, "evals %ld/%ld rows %zu/%zu", r.evaluations, r2.evaluations, r.log_count, r2.log_count);
    }
    run_result_free(&r2);
    cfg.seed = 2025;
    ga_run(&cfg, &r2);
    record("TC26", "Different seed gives a different search trajectory", "logs differ",
           r.log_count != r2.log_count || !logs_equal(&r, &r2, r.log_count),
           "rows %zu vs %zu", r.log_count, r2.log_count);
    run_result_free(&r);
    run_result_free(&r2);

    /* budget termination (GA mid-generation, budget < population, random) */
    config_default(&cfg);
    cfg.n = 32; cfg.max_evaluations = 1234; cfg.max_generations = 1000000; cfg.seed = 8;
    ga_run(&cfg, &r);
    record("TC27", "GA stops exactly at the evaluation budget (N=32, budget 1234)",
           "evals=1234, reason=max_evaluations", r.evaluations == 1234 && r.reason == TERM_MAX_EVALUATIONS && !r.found,
           "evals=%ld reason=%s", r.evaluations, termination_name(r.reason));
    run_result_free(&r);
    cfg.max_evaluations = 40; cfg.population_size = 100;
    ga_run(&cfg, &r);
    record("TC28", "Budget (40) smaller than the population (100): stops during generation 0",
           "evals=40, generation 0", r.evaluations == 40 && r.generations == 0 && r.reason == TERM_MAX_EVALUATIONS,
           "evals=%ld gen=%ld", r.evaluations, r.generations);
    run_result_free(&r);
    cfg.max_evaluations = 777;
    random_search_run(&cfg, &r);
    record("TC29", "Random search stops exactly at the evaluation budget (N=32, budget 777)",
           "evals=777, reason=max_evaluations", r.evaluations == 777 && r.reason == TERM_MAX_EVALUATIONS,
           "evals=%ld reason=%s", r.evaluations, termination_name(r.reason));
    run_result_free(&r);

    /* failure reporting */
    config_default(&cfg);
    cfg.n = 32; cfg.max_evaluations = 300; cfg.seed = 4;
    ga_run(&cfg, &r);
    tmp = tmpfile();
    result_print(&r, tmp);
    rewind(tmp);
    got = fread(buf, 1, sizeof buf - 1, tmp);
    buf[got] = '\0';
    fclose(tmp);
    record("TC30", "Unsuccessful run is labelled as an unsuccessful search, not as proof of no solution",
           "found=0; text contains 'UNSUCCESSFUL SEARCH' and 'does not prove'",
           !r.found && !r.validated && strstr(buf, "UNSUCCESSFUL SEARCH") != NULL && strstr(buf, "does not prove") != NULL,
           "found=%d label_present=%d", r.found, strstr(buf, "UNSUCCESSFUL SEARCH") != NULL);
    run_result_free(&r);

    /* every claimed solution is validated */
    for (t = 0; t < 40; t++) {
        config_default(&cfg);
        cfg.n = (t % 2) ? 8 : 6; cfg.seed = (uint64_t)t; cfg.max_evaluations = 200000;
        ga_run(&cfg, &r);
        if (r.found) {
            found++;
            if (validate_solution(r.best_genes, cfg.n, NULL, 0) != VAL_OK || count_conflicts(r.best_genes, cfg.n) != 0 ||
                !r.validated || r.best_conflicts != 0) validated_ok = 0;
        }
        run_result_free(&r);
    }
    record("TC31", "Every claimed solution (40 GA runs, N=6 and 8) passes the independent validator",
           "all found runs validated, at least one found", validated_ok && found > 0, "found=%d/40 validated_ok=%d", found, validated_ok);

    config_default(&cfg);
    cfg.n = 8; cfg.max_evaluations = 1000000; cfg.seed = 1;
    random_search_run(&cfg, &r);
    record("TC32", "Random-search baseline uses the same chromosome + validator and solves N=8 within 1e6 evaluations",
           "found, validated", r.found && r.validated && validate_solution(r.best_genes, 8, NULL, 0) == VAL_OK,
           "found=%d evals=%ld", r.found, r.evaluations);
    run_result_free(&r);

    config_default(&cfg);
    cfg.n = NQ_MAX_N; cfg.max_evaluations = 2000; cfg.population_size = 20; cfg.seed = 1;
    ga_run(&cfg, &r);
    record("TC33", "Largest supported board N=200 runs and respects the budget", "evals=2000, no crash",
           r.evaluations == 2000, "evals=%ld best=%d", r.evaluations, r.best_conflicts);
    run_result_free(&r);
}

static void test_logging_and_stats(void)
{
    GAConfig cfg;
    RunResult r;
    FILE *f;
    char line[256];
    int lines = 0, header_ok = 0;
    double v[] = {4, 1, 3, 2}, w[] = {2, 4, 4, 4, 5, 5, 7, 9};
    double med, mean, sd;
    long lv = 0;

    config_default(&cfg);
    cfg.n = 12; cfg.seed = 9;
    ga_run(&cfg, &r);
    log_write_csv(&r, "build/test_log.csv");
    f = fopen("build/test_log.csv", "r");
    if (f != NULL) {
        while (fgets(line, sizeof line, f) != NULL) {
            if (lines == 0 && strncmp(line, "generation,best_conflicts,avg_conflicts,worst_conflicts,cumulative_evaluations", 78) == 0) header_ok = 1;
            lines++;
        }
        fclose(f);
    }
    record("TC34", "CSV progress log has the required header and one row per logged generation",
           "header ok; rows = log_count", header_ok && (size_t)lines == r.log_count + 1, "lines=%d log_count=%zu", lines, r.log_count);
    record("TC35", "Log writer reports failure for an unwritable path", "returns -1",
           log_write_csv(&r, "/nonexistent_dir_xyz/log.csv") == -1, "%s", "returns -1");
    run_result_free(&r);

    med = stats_percentile(v, 4, 0.5);
    mean = stats_mean(w, 8);
    sd = stats_sd(w, 8);
    record("TC36", "Statistics by hand: median{1,2,3,4}=2.5; mean{2,4,4,4,5,5,7,9}=5; sample SD=2.13809",
           "2.5 / 5 / 2.138", med > 2.4999 && med < 2.5001 && mean == 5.0 && sd > 2.1380 && sd < 2.1382,
           "%.4f / %.4f / %.4f", med, mean, sd);

    record("TC37", "Strict number parsing rejects '12abc', '', overflow, out-of-range; accepts ' 42 '",
           "4 rejections, 1 acceptance",
           parse_long("12abc", 0, 100, &lv) != 0 && parse_long("", 0, 100, &lv) != 0 &&
           parse_long("99999999999999999999", 0, 100, &lv) != 0 && parse_long("101", 0, 100, &lv) != 0 &&
           parse_long(" 42 ", 0, 100, &lv) == 0 && lv == 42,
           "lv=%ld", lv);
}

static int read_lines_without_last_column(const char *path, char lines[][1024], int max)
{
    FILE *f = fopen(path, "r");
    int n = 0;
    char *comma;
    if (f == NULL) return -1;
    while (n < max && fgets(lines[n], 1024, f) != NULL) {
        comma = strrchr(lines[n], ',');
        if (comma != NULL && n > 0) *comma = '\0';        /* drop time_sec */
        n++;
    }
    fclose(f);
    return n;
}

static int run_quiet(const ExperimentSpec *s, char *err, size_t n)
{
    FILE *sink = tmpfile();
    int rc = experiment_run(s, sink, err, n);
    if (sink != NULL) fclose(sink);
    return rc;
}

static void test_experiment(void)
{
    ExperimentSpec s;
    char err[256] = "";
    int rc_valid, rc_miss, rc_size, rc_prob, rc_file;
    static char l1[40][1024], l2[40][1024];
    int n1, n2, i, same_rows = 1;

    experiment_spec_init(&s);
    rc_valid = experiment_load("tests/data/exp_valid.cfg", &s, err, sizeof err);
    record("TC38", "Valid experiment file loads (2 sizes, 2 configs, 3 seeds from rule base_seed+i)",
           "accepted; seeds 7,8,9", rc_valid == 0 && s.size_count == 2 && s.config_count == 2 && s.repetitions == 3 &&
           s.seeds != NULL && s.seeds[0] == 7 && s.seeds[2] == 9 && s.random_baseline == 1,
           "rc=%d err='%s'", rc_valid, err);
    if (rc_valid == 0) {
        strcpy(s.output, "build/test_exp_a.csv");
        strcpy(s.summary, "build/test_exp_a_summary.csv");
        rc_file = run_quiet(&s, err, sizeof err);
        n1 = read_lines_without_last_column("build/test_exp_a.csv", l1, 40);
        strcpy(s.output, "build/test_exp_b.csv");
        strcpy(s.summary, "build/test_exp_b_summary.csv");
        rc_file |= run_quiet(&s, err, sizeof err);
        n2 = read_lines_without_last_column("build/test_exp_b.csv", l2, 40);
        for (i = 0; i < n1 && i < n2; i++) if (strcmp(l1[i], l2[i]) != 0) same_rows = 0;
        /* 2 sizes x (2 GA + random) x 3 runs = 18 rows + header */
        record("TC39", "Batch mode: 18 run rows + header; repeating it reproduces every column except time",
               "19 lines, identical", rc_file == 0 && n1 == 19 && n1 == n2 && same_rows, "rc=%d lines=%d/%d identical=%d", rc_file, n1, n2, same_rows);
    }
    experiment_spec_free(&s);

    experiment_spec_init(&s);
    rc_miss = experiment_load("tests/data/exp_missing_budget.cfg", &s, err, sizeof err);
    record("TC40", "Experiment file with a missing budget for one size is rejected", "rejected with message",
           rc_miss != 0 && strstr(err, "budget") != NULL, "rc=%d err='%s'", rc_miss, err);
    experiment_spec_free(&s);
    experiment_spec_init(&s);
    rc_size = experiment_load("tests/data/exp_bad_size.cfg", &s, err, sizeof err);
    record("TC41", "Experiment file listing N=3 (unsolvable) is rejected", "rejected with message",
           rc_size != 0 && strstr(err, "no solution") != NULL, "rc=%d err='%s'", rc_size, err);
    experiment_spec_free(&s);
    experiment_spec_init(&s);
    rc_prob = experiment_load("tests/data/exp_bad_prob.cfg", &s, err, sizeof err);
    record("TC42", "Experiment config with mutation probability 1.5 is rejected", "rejected",
           rc_prob != 0, "rc=%d err='%s'", rc_prob, err);
    experiment_spec_free(&s);
    experiment_spec_init(&s);
    rc_file = experiment_load("tests/data/does_not_exist.cfg", &s, err, sizeof err);
    record("TC43", "Missing experiment file is reported, not a crash", "rejected with message",
           rc_file != 0 && strstr(err, "cannot open") != NULL, "rc=%d err='%s'", rc_file, err);
    experiment_spec_free(&s);
    experiment_spec_init(&s);
    rc_file = experiment_load("tests/data/exp_dup_size.cfg", &s, err, sizeof err);
    record("TC44", "Experiment file listing the same board size twice (8,8) is rejected", "rejected with message",
           rc_file != 0 && strstr(err, "listed twice") != NULL, "rc=%d err='%s'", rc_file, err);
    experiment_spec_free(&s);
    experiment_spec_init(&s);
    rc_file = experiment_load("tests/data/exp_bad_name.cfg", &s, err, sizeof err);
    record("TC45", "Experiment file defining configuration name A twice is rejected", "rejected with message",
           rc_file != 0 && strstr(err, "used twice") != NULL, "rc=%d err='%s'", rc_file, err);
    experiment_spec_free(&s);
}

int main(void)
{
    printf("| ID | Test | Expected | Actual | Result |\n|---|---|---|---|---|\n");
    test_validator_and_fitness();
    test_initialisation_and_copy();
    test_crossover();
    test_mutation();
    test_selection();
    test_config();
    test_special_n();
    test_runs();
    test_logging_and_stats();
    test_experiment();
    printf("\n**Summary: %d tests, %d passed, %d failed.**\n", g_total, g_total - g_failed, g_failed);
    return g_failed == 0 ? 0 : 1;
}
