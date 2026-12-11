#include "ga.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"
#include "crossover.h"
#include "individual.h"
#include "mutation.h"
#include "result.h"
#include "rng.h"
#include "selection.h"
#include "util.h"

#define RANDOM_SEARCH_SEED_MASK 0x5DEECE66D1A2B3C4ULL

static int log_population(RunResult *res, long generation, const Population *pop, int count)
{
    GenerationStat st;
    int i, best, worst;
    double sum = 0.0;

    if (count <= 0) return 0;
    memset(&st, 0, sizeof st);
    best = worst = pop->members[0].conflicts;
    for (i = 0; i < count; i++) {
        int c = pop->members[i].conflicts;
        if (c < best) best = c;
        if (c > worst) worst = c;
        sum += c;
    }
    st.generation = generation;
    st.best_conflicts = best;
    st.avg_conflicts = sum / count;
    st.worst_conflicts = worst;
    st.cumulative_evaluations = res->evaluations;
    return run_result_log_append(res, &st);
}

static void fail(RunResult *res, TerminationReason why, const char *msg)
{
    res->reason = why;
    snprintf(res->message, sizeof res->message, "%s", msg);
}

int ga_run(const GAConfig *cfg, RunResult *res)
{
    char err[128];
    Population cur = {0}, nxt = {0}, tmp;
    Individual c1 = {0}, c2 = {0};
    Selector sel = {0};
    int *order = NULL;
    Rng rng;
    double t0;
    long gen = 0;
    int filled = 0, i, stop = 0, rc = 0;

    if (run_result_prepare(res, cfg, "GA") != 0) {
        fail(res, TERM_INTERNAL_ERROR, "out of memory");
        return -1;
    }
    if (config_validate(cfg, err, sizeof err) != 0) {
        fail(res, TERM_INVALID_CONFIG, err);
        return -1;
    }
    if (!nqueens_has_solution(cfg->n)) {
        fail(res, TERM_IMPOSSIBLE,
             "the N-Queens problem has no solution for N = 2 or N = 3 (proved mathematically, "
             "not a search failure); nothing was searched");
        return 0;
    }

    t0 = time_now_sec();
    rng_seed(&rng, cfg->seed);

    order = malloc((size_t)cfg->population_size * sizeof *order);
    if (order == NULL || population_init(&cur, cfg->population_size, cfg->n) != 0 ||
        population_init(&nxt, cfg->population_size, cfg->n) != 0 ||
        individual_init(&c1, cfg->n) != 0 || individual_init(&c2, cfg->n) != 0 ||
        selector_init(&sel, cfg) != 0) {
        fail(res, TERM_INTERNAL_ERROR, "out of memory");
        rc = -1;
        goto cleanup;
    }

    /* ---- generation 0: random permutations ---- */
    for (i = 0; i < cur.size && !stop; i++) {
        EvalStatus st;
        individual_shuffle(&cur.members[i], &rng);
        st = result_evaluate(res, &cur.members[i]);
        if (st == EVAL_OK) { filled = i + 1; continue; }
        stop = 1;
        if (st == EVAL_SOLUTION) filled = i + 1;
        else if (st == EVAL_BUDGET) { filled = i; res->reason = TERM_MAX_EVALUATIONS; }
        else { filled = i + 1; rc = -1; }
    }
    if (log_population(res, 0, &cur, filled) != 0) { fail(res, TERM_INTERNAL_ERROR, "out of memory"); rc = -1; stop = 1; }

    /* ---- generations 1, 2, ... ---- */
    while (!stop) {
        int e, k;

        if (gen >= cfg->max_generations) { res->reason = TERM_MAX_GENERATIONS; break; }
        if (res->evaluations >= cfg->max_evaluations) { res->reason = TERM_MAX_EVALUATIONS; break; }

        if (selector_prepare(&sel, &cur) != 0 || population_rank_order(&cur, order) != 0) {
            fail(res, TERM_INTERNAL_ERROR, "out of memory");
            rc = -1;
            break;
        }
        gen++;
        /* elitism: the best `elite_count` survive unchanged (deep copies) */
        for (e = 0; e < cfg->elite_count; e++)
            individual_copy(&nxt.members[e], &cur.members[order[e]]);
        filled = cfg->elite_count;

        while (filled < nxt.size && !stop) {
            int a = selector_select(&sel, &cur, &rng);
            int b = selector_select(&sel, &cur, &rng);
            Individual *child[2];
            crossover_apply(&cur.members[a], &cur.members[b], &c1, &c2, cfg->crossover_prob, &rng);
            mutation_apply(&c1, cfg->mutation_op, cfg->mutation_prob, &rng);
            mutation_apply(&c2, cfg->mutation_op, cfg->mutation_prob, &rng);
            child[0] = &c1;
            child[1] = &c2;
            for (k = 0; k < 2 && filled < nxt.size && !stop; k++) {
                EvalStatus st = result_evaluate(res, child[k]);
                if (st == EVAL_BUDGET) {
                    res->reason = TERM_MAX_EVALUATIONS;
                    stop = 1;
                    break;
                }
                individual_copy(&nxt.members[filled], child[k]);
                filled++;
                if (st == EVAL_SOLUTION) stop = 1;
                else if (st == EVAL_ERROR) { stop = 1; rc = -1; }
            }
        }

        if (log_population(res, gen, &nxt, filled) != 0) {
            fail(res, TERM_INTERNAL_ERROR, "out of memory");
            rc = -1;
            break;
        }
        if (!stop) { tmp = cur; cur = nxt; nxt = tmp; }   /* swap buffers */
    }

    res->generations = gen;

cleanup:
    selector_free(&sel);
    individual_free(&c1);
    individual_free(&c2);
    population_free(&cur);
    population_free(&nxt);
    free(order);
    result_finalize(res, time_now_sec() - t0);
    return rc;
}

int random_search_run(const GAConfig *cfg, RunResult *res)
{
    char err[128];
    Individual cand = {0};
    Rng rng;
    double t0;
    int rc = 0;

    if (run_result_prepare(res, cfg, "RANDOM") != 0) {
        fail(res, TERM_INTERNAL_ERROR, "out of memory");
        return -1;
    }
    if (config_validate_random(cfg, err, sizeof err) != 0) {
        fail(res, TERM_INVALID_CONFIG, err);
        return -1;
    }
    if (!nqueens_has_solution(cfg->n)) {
        fail(res, TERM_IMPOSSIBLE,
             "the N-Queens problem has no solution for N = 2 or N = 3; nothing was searched");
        return 0;
    }
    if (individual_init(&cand, cfg->n) != 0) {
        fail(res, TERM_INTERNAL_ERROR, "out of memory");
        return -1;
    }

    t0 = time_now_sec();
    /* Decorrelate from the GA: with the same seed the GA's initial population
     * would otherwise be exactly the first random-search samples. */
    rng_seed(&rng, cfg->seed ^ RANDOM_SEARCH_SEED_MASK);
    for (;;) {
        EvalStatus st;
        individual_shuffle(&cand, &rng);
        st = result_evaluate(res, &cand);
        if (st == EVAL_SOLUTION) break;
        if (st == EVAL_BUDGET) { res->reason = TERM_MAX_EVALUATIONS; break; }
        if (st == EVAL_ERROR) { rc = -1; break; }
    }
    individual_free(&cand);
    result_finalize(res, time_now_sec() - t0);
    return rc;
}
