#include "experiment.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "config.h"
#include "ga.h"
#include "result.h"
#include "stats.h"
#include "util.h"

#define ERR(...) \
    do { if (err != NULL && err_size > 0) snprintf(err, err_size, __VA_ARGS__); return -1; } while (0)
/* sets the error message without returning (err may be NULL) */
#define SET_ERR(...) \
    do { if (err != NULL && err_size > 0) snprintf(err, err_size, __VA_ARGS__); } while (0)

void experiment_spec_init(ExperimentSpec *s)
{
    memset(s, 0, sizeof *s);
    s->repetitions = 10;
    s->base_seed = 1;
    s->population = 100;
    s->tournament_size = 3;
    s->crossover_prob = 0.9;
    s->elite = 2;
    s->max_generations = 100000000L;
}

void experiment_spec_free(ExperimentSpec *s)
{
    free(s->seeds);
    s->seeds = NULL;
}

/* split `s` in place on commas; returns number of tokens (<= max) or -1 */
static int split_commas(char *s, char **tok, int max)
{
    int n = 0;
    char *p = s;
    for (;;) {
        char *comma = strchr(p, ',');
        if (n >= max) return -1;
        tok[n++] = p;
        if (comma == NULL) break;
        *comma = '\0';
        p = comma + 1;
    }
    for (int i = 0; i < n; i++) str_trim(tok[i]);
    return n;
}

static int parse_config_line(const char *rest, ExperimentSpec *spec, char *err, size_t err_size)
{
    /* rest = "NAME = selection mutation pm" */
    char name[64], sel[32], mut[32], prob[32], extra[8];
    NamedConfig *nc;
    double pm;
    if (spec->config_count >= EXP_MAX_CONFIGS) ERR("too many configurations (max %d)", EXP_MAX_CONFIGS);
    if (sscanf(rest, "%63s = %31s %31s %31s %7s", name, sel, mut, prob, extra) != 4)
        ERR("bad config line, expected: config NAME = <tournament|rank> <swap|inversion> <mutation_prob>");
    nc = &spec->configs[spec->config_count];
    if (strlen(name) >= sizeof nc->name) ERR("config name '%s' is too long", name);
    /* the name becomes a CSV field and a row label, so keep it simple and unique */
    for (const char *p = name; *p != '\0'; p++)
        if (!isalnum((unsigned char)*p) && *p != '_' && *p != '-')
            ERR("config name '%s' may contain only letters, digits, '_' and '-'", name);
    if (strcasecmp(name, "RANDOM") == 0) ERR("config name 'RANDOM' is reserved for the random baseline");
    for (int k = 0; k < spec->config_count; k++)
        if (strcmp(spec->configs[k].name, name) == 0) ERR("config name '%s' is used twice", name);
    strcpy(nc->name, name);
    if (parse_selection(sel, &nc->selection) != 0) ERR("config %s: unknown selection '%s'", name, sel);
    if (parse_mutation(mut, &nc->mutation) != 0) ERR("config %s: unknown mutation '%s'", name, mut);
    if (parse_double(prob, 0.0, 1.0, &pm) != 0) ERR("config %s: mutation probability '%s' not in [0,1]", name, prob);
    nc->mutation_prob = pm;
    spec->config_count++;
    return 0;
}

static int apply_key(ExperimentSpec *spec, const char *key, char *val, char *err, size_t err_size)
{
    long lv;
    double dv;
    char *tok[1024];
    int cnt, i;

    if (strcmp(key, "sizes") == 0) {
        cnt = split_commas(val, tok, EXP_MAX_SIZES);
        if (cnt < 1) ERR("sizes: expected 1..%d comma-separated values", EXP_MAX_SIZES);
        for (i = 0; i < cnt; i++) {
            if (parse_long(tok[i], 1, NQ_MAX_N, &lv) != 0) ERR("sizes: '%s' is not an integer in 1..%d", tok[i], NQ_MAX_N);
            if (!nqueens_has_solution((int)lv)) ERR("sizes: N=%ld has no solution; remove it from the experiment", lv);
            for (int k = 0; k < i; k++)
                if (spec->sizes[k] == (int)lv) ERR("sizes: N=%ld is listed twice", lv);
            spec->sizes[i] = (int)lv;
            spec->budgets[i] = 0;
        }
        spec->size_count = cnt;
    } else if (strcmp(key, "budget") == 0) {
        cnt = split_commas(val, tok, EXP_MAX_SIZES);
        if (cnt < 1) ERR("budget: expected N:budget pairs");
        if (spec->size_count == 0) ERR("budget must appear after sizes");
        for (i = 0; i < cnt; i++) {
            char *colon = strchr(tok[i], ':');
            long n, b;
            int k, hit = 0;
            if (colon == NULL) ERR("budget: '%s' is not of the form N:budget", tok[i]);
            *colon = '\0';
            if (parse_long(tok[i], 1, NQ_MAX_N, &n) != 0 || parse_long(colon + 1, 1, 2000000000L, &b) != 0)
                ERR("budget: bad pair '%s:%s'", tok[i], colon + 1);
            for (k = 0; k < spec->size_count; k++)
                if (spec->sizes[k] == (int)n) { spec->budgets[k] = b; hit = 1; }
            if (!hit) ERR("budget given for N=%ld which is not in sizes", n);
        }
    } else if (strcmp(key, "repetitions") == 0) {
        if (parse_long(val, 1, 100000, &lv) != 0) ERR("repetitions must be an integer in 1..100000");
        spec->repetitions = (int)lv;
    } else if (strcmp(key, "base_seed") == 0) {
        if (parse_u64(val, &spec->base_seed) != 0) ERR("base_seed must be a non-negative integer");
    } else if (strcmp(key, "seeds") == 0) {
        char *copy = strdup(val);
        char **t = malloc(100000 * sizeof *t);
        if (copy == NULL || t == NULL) { free(copy); free(t); ERR("out of memory"); }
        cnt = split_commas(copy, t, 100000);
        if (cnt < 1) { free(copy); free(t); ERR("seeds: expected a comma-separated list"); }
        free(spec->seeds);
        spec->seeds = malloc((size_t)cnt * sizeof *spec->seeds);
        if (spec->seeds == NULL) { free(copy); free(t); ERR("out of memory"); }
        for (i = 0; i < cnt; i++) {
            if (parse_u64(t[i], &spec->seeds[i]) != 0) {
                char bad[64];
                snprintf(bad, sizeof bad, "%s", t[i]);
                free(copy); free(t);
                ERR("seeds: '%s' is not a non-negative integer", bad);
            }
        }
        spec->repetitions = cnt;
        spec->explicit_seeds = 1;
        free(copy);
        free(t);
    } else if (strcmp(key, "population") == 0) {
        if (parse_long(val, 2, NQ_MAX_POPULATION, &lv) != 0) ERR("population must be in 2..%d", NQ_MAX_POPULATION);
        spec->population = (int)lv;
    } else if (strcmp(key, "tournament_size") == 0) {
        if (parse_long(val, 1, NQ_MAX_POPULATION, &lv) != 0) ERR("tournament_size must be a positive integer");
        spec->tournament_size = (int)lv;
    } else if (strcmp(key, "crossover") == 0) {
        if (parse_double(val, 0.0, 1.0, &dv) != 0) ERR("crossover must be in [0,1]");
        spec->crossover_prob = dv;
    } else if (strcmp(key, "elite") == 0) {
        if (parse_long(val, 0, NQ_MAX_POPULATION, &lv) != 0) ERR("elite must be a non-negative integer");
        spec->elite = (int)lv;
    } else if (strcmp(key, "max_generations") == 0) {
        if (parse_long(val, 0, 2000000000L, &lv) != 0) ERR("max_generations must be a non-negative integer");
        spec->max_generations = lv;
    } else if (strcmp(key, "random_baseline") == 0) {
        if (strcmp(val, "yes") == 0 || strcmp(val, "true") == 0 || strcmp(val, "1") == 0) spec->random_baseline = 1;
        else if (strcmp(val, "no") == 0 || strcmp(val, "false") == 0 || strcmp(val, "0") == 0) spec->random_baseline = 0;
        else ERR("random_baseline must be yes or no");
    } else if (strcmp(key, "output") == 0) {
        if (val[0] == '\0' || strlen(val) >= sizeof spec->output - 16) ERR("output: bad file name");
        strcpy(spec->output, val);
    } else {
        ERR("unknown key '%s'", key);
    }
    return 0;
}

int experiment_finalize_spec(ExperimentSpec *spec, char *err, size_t err_size)
{
    int i;
    char *dot;
    if (spec->size_count < 1) ERR("no board sizes specified");
    for (i = 0; i < spec->size_count; i++)
        if (spec->budgets[i] < 1) ERR("no evaluation budget given for N=%d", spec->sizes[i]);
    if (spec->config_count < 1 && !spec->random_baseline) ERR("no GA configuration and no random baseline selected");
    if (spec->output[0] == '\0') ERR("no output file name specified");
    if (spec->elite >= spec->population) ERR("elite (%d) must be smaller than population (%d)", spec->elite, spec->population);
    for (i = 0; i < spec->config_count; i++) {
        if (spec->configs[i].selection == SEL_TOURNAMENT && spec->tournament_size > spec->population)
            ERR("tournament_size larger than population");
    }
    if (spec->seeds == NULL) {
        spec->seeds = malloc((size_t)spec->repetitions * sizeof *spec->seeds);
        if (spec->seeds == NULL) ERR("out of memory");
        for (i = 0; i < spec->repetitions; i++) spec->seeds[i] = spec->base_seed + (uint64_t)i;
    }
    strcpy(spec->summary, spec->output);
    dot = strrchr(spec->summary, '.');
    if (dot != NULL && strchr(dot, '/') == NULL) *dot = '\0';
    strcat(spec->summary, "_summary.csv");
    return 0;
}

int experiment_load(const char *path, ExperimentSpec *spec, char *err, size_t err_size)
{
    FILE *f = fopen(path, "r");
    char line[1024];
    int lineno = 0;
    if (err != NULL && err_size > 0) err[0] = '\0';
    if (f == NULL) ERR("cannot open experiment file '%s'", path);
    while (fgets(line, sizeof line, f) != NULL) {
        char *eq, *hash;
        char msg[160];
        lineno++;
        if (strchr(line, '\n') == NULL && !feof(f)) { fclose(f); ERR("line %d is too long", lineno); }
        hash = strchr(line, '#');
        if (hash != NULL) *hash = '\0';
        str_trim(line);
        if (line[0] == '\0') continue;
        msg[0] = '\0';
        if (strncmp(line, "config", 6) == 0 && (line[6] == ' ' || line[6] == '\t')) {
            if (parse_config_line(line + 7, spec, msg, sizeof msg) != 0) {
                fclose(f);
                ERR("%s line %d: %s", path, lineno, msg);
            }
            continue;
        }
        eq = strchr(line, '=');
        if (eq == NULL) { fclose(f); ERR("%s line %d: expected key = value", path, lineno); }
        *eq = '\0';
        str_trim(line);
        str_trim(eq + 1);
        if (apply_key(spec, line, eq + 1, msg, sizeof msg) != 0) {
            fclose(f);
            ERR("%s line %d: %s", path, lineno, msg);
        }
    }
    if (ferror(f)) { fclose(f); ERR("read error on '%s'", path); }
    fclose(f);
    return experiment_finalize_spec(spec, err, err_size);
}

/* ---------------------------------------------------------------- */

typedef struct {
    int found;
    int best_conflicts;
    long evals;
    long gens;
    double time;
} RunRec;

static void write_chromosome(FILE *f, const RunResult *r)
{
    int i;
    for (i = 0; i < r->config.n; i++) fprintf(f, "%d%s", r->best_genes[i], i + 1 < r->config.n ? " " : "");
}

static int summarize_group(FILE *sf, FILE *out, const char *name, int n, long budget,
                           const RunRec *recs, int count)
{
    double *ev = malloc((size_t)count * sizeof *ev);
    double *tm = malloc((size_t)count * sizeof *tm);
    double *bc = malloc((size_t)count * sizeof *bc);
    double *gn = malloc((size_t)count * sizeof *gn);
    size_t ns = 0, nu = 0;
    int i;
    double me, sde, med, q1, q3, mt, sdt, mb, sdb, mg;

    if (!ev || !tm || !bc || !gn) { free(ev); free(tm); free(bc); free(gn); return -1; }
    for (i = 0; i < count; i++) {
        tm[i] = recs[i].time;
        gn[i] = (double)recs[i].gens;
        if (recs[i].found) ev[ns++] = (double)recs[i].evals;
        else bc[nu++] = (double)recs[i].best_conflicts;
    }
    mt = stats_mean(tm, (size_t)count);
    sdt = stats_sd(tm, (size_t)count);
    mg = stats_mean(gn, (size_t)count);
    me = stats_mean(ev, ns);
    sde = stats_sd(ev, ns);
    mb = stats_mean(bc, nu);
    sdb = stats_sd(bc, nu);
    med = stats_percentile(ev, ns, 0.5);
    q1 = stats_percentile(ev, ns, 0.25);
    q3 = stats_percentile(ev, ns, 0.75);

    fprintf(sf, "%s,%d,%ld,%d,%zu,%.4f,", name, n, budget, count, ns, (double)ns / count);
    if (ns > 0) fprintf(sf, "%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,", me, sde, med, q1, q3, q3 - q1);
    else fputs("NA,NA,NA,NA,NA,NA,", sf);
    fprintf(sf, "%.6f,%.6f,", mt, sdt);
    if (nu > 0) fprintf(sf, "%.3f,%.3f,", mb, sdb);
    else fputs("NA,NA,", sf);
    fprintf(sf, "%.2f\n", mg);

    fprintf(out, "%-8s N=%-3d budget=%-8ld success=%2zu/%-3d", name, n, budget, ns, count);
    if (ns > 0) fprintf(out, " evals(succ): mean=%.0f sd=%.0f med=%.0f IQR=%.0f", me, sde, med, q3 - q1);
    else fputs(" evals(succ): none", out);
    if (nu > 0) fprintf(out, " | final best conflicts (unsucc) mean=%.2f", mb);
    fprintf(out, " | time mean=%.4fs\n", mt);
    free(ev); free(tm); free(bc); free(gn);
    return 0;
}

int experiment_run(const ExperimentSpec *spec, FILE *out, char *err, size_t err_size)
{
    FILE *raw, *sum;
    char raw_tmp[300], sum_tmp[300];
    int s, a, r, algos = spec->config_count + (spec->random_baseline ? 1 : 0);
    int ok = 1;
    long total = (long)spec->size_count * algos * spec->repetitions;
    RunRec *recs = malloc((size_t)spec->repetitions * sizeof *recs);

    if (err != NULL && err_size > 0) err[0] = '\0';
    if (recs == NULL) ERR("out of memory");
    snprintf(raw_tmp, sizeof raw_tmp, "%s.tmp", spec->output);
    snprintf(sum_tmp, sizeof sum_tmp, "%s.tmp", spec->summary);
    raw = fopen(raw_tmp, "w");
    if (raw == NULL) { free(recs); ERR("cannot create '%s'", raw_tmp); }
    sum = fopen(sum_tmp, "w");
    if (sum == NULL) { fclose(raw); remove(raw_tmp); free(recs); ERR("cannot create '%s'", sum_tmp); }

    fputs("algorithm,n,run,seed,budget,population,tournament_size,crossover_prob,selection,"
          "mutation,mutation_prob,elite,found,termination,best_conflicts,generations,evaluations,"
          "best_chromosome,time_sec\n", raw);
    fputs("algorithm,n,budget,runs,successes,success_rate,mean_evals_success,sd_evals_success,"
          "median_evals_success,q1_evals_success,q3_evals_success,iqr_evals_success,mean_time_sec,"
          "sd_time_sec,mean_best_conflicts_unsuccessful,sd_best_conflicts_unsuccessful,"
          "mean_generations\n", sum);

    fprintf(out, "Experiment: %d size(s) x %d method(s) x %d run(s) = %ld runs\n",
            spec->size_count, algos, spec->repetitions, total);
    for (s = 0; s < spec->size_count && ok; s++) {
        for (a = 0; a < algos && ok; a++) {
            int is_random = a >= spec->config_count;
            const char *name = is_random ? "RANDOM" : spec->configs[a].name;
            for (r = 0; r < spec->repetitions && ok; r++) {
                GAConfig cfg;
                RunResult res;
                int rc;
                config_default(&cfg);
                cfg.n = spec->sizes[s];
                cfg.population_size = spec->population;
                cfg.max_generations = spec->max_generations;
                cfg.max_evaluations = spec->budgets[s];
                cfg.tournament_size = spec->tournament_size;
                cfg.crossover_prob = spec->crossover_prob;
                cfg.elite_count = spec->elite;
                cfg.seed = spec->seeds[r];
                if (!is_random) {
                    cfg.selection = spec->configs[a].selection;
                    cfg.mutation_op = spec->configs[a].mutation;
                    cfg.mutation_prob = spec->configs[a].mutation_prob;
                }
                rc = is_random ? random_search_run(&cfg, &res) : ga_run(&cfg, &res);
                if (rc != 0) {
                    SET_ERR("run failed (%s, N=%d, seed=%llu): %s", name, cfg.n,
                             (unsigned long long)cfg.seed, res.message);
                    run_result_free(&res);
                    ok = 0;
                    break;
                }
                recs[r].found = res.found;
                recs[r].best_conflicts = res.best_conflicts;
                recs[r].evals = res.evaluations;
                recs[r].gens = res.generations;
                recs[r].time = res.elapsed_sec;
                fprintf(raw, "%s,%d,%d,%llu,%ld,%d,%d,%.4f,%s,%s,%.4f,%d,%d,%s,%d,%ld,%ld,",
                        name, cfg.n, r, (unsigned long long)cfg.seed, cfg.max_evaluations,
                        is_random ? 0 : cfg.population_size, is_random ? 0 : cfg.tournament_size,
                        is_random ? 0.0 : cfg.crossover_prob,
                        is_random ? "none" : selection_name(cfg.selection),
                        is_random ? "none" : mutation_name(cfg.mutation_op),
                        is_random ? 0.0 : cfg.mutation_prob, is_random ? 0 : cfg.elite_count,
                        res.found, termination_name(res.reason), res.best_conflicts,
                        res.generations, res.evaluations);
                write_chromosome(raw, &res);
                fprintf(raw, ",%.6f\n", res.elapsed_sec);
                run_result_free(&res);
            }
            if (ok && summarize_group(sum, out, name, spec->sizes[s], spec->budgets[s],
                                      recs, spec->repetitions) != 0) {
                SET_ERR("out of memory");
                ok = 0;
            }
        }
    }
    free(recs);
    if (ferror(raw) || ferror(sum)) ok = 0;
    if (fclose(raw) != 0) ok = 0;
    if (fclose(sum) != 0) ok = 0;
    if (!ok) {
        if (err == NULL || err[0] == '\0') SET_ERR("write error");
        remove(raw_tmp);
        remove(sum_tmp);
        return -1;
    }
    if (rename(raw_tmp, spec->output) != 0 || rename(sum_tmp, spec->summary) != 0) {
        SET_ERR("cannot move result files into place");
        return -1;
    }
    fprintf(out, "Raw results: %s\nSummary:     %s\n", spec->output, spec->summary);
    return 0;
}
