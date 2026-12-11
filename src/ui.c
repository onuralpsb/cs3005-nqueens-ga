#include "ui.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"
#include "experiment.h"
#include "ga.h"
#include "individual.h"
#include "logger.h"
#include "result.h"
#include "util.h"
#include "validator.h"

/* ---------------------------------------------------------------- */
/* helpers                                                           */

/* Reads one line (without newline). Returns 0 on EOF. Over-long input is
 * consumed to the end of the line and truncated. */
static int read_line(char *buf, size_t size)
{
    size_t len;
    int c;
    if (fgets(buf, (int)size, stdin) == NULL) return 0;
    len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[--len] = '\0';
    } else {
        while ((c = getchar()) != '\n' && c != EOF) { /* discard rest */ }
    }
    str_trim(buf);
    return 1;
}

/* Prompt until valid (blank keeps the current value). Returns 0 on EOF. */
static int ask_long(const char *label, long cur, long min, long max, long *out)
{
    char buf[128];
    for (;;) {
        printf("%s [%ld]: ", label, cur);
        fflush(stdout);
        if (!read_line(buf, sizeof buf)) return 0;
        if (buf[0] == '\0') { *out = cur; return 1; }
        if (parse_long(buf, min, max, out) == 0) return 1;
        printf("  invalid: enter an integer in %ld..%ld\n", min, max);
    }
}

static int ask_double(const char *label, double cur, double min, double max, double *out)
{
    char buf[128];
    for (;;) {
        printf("%s [%g]: ", label, cur);
        fflush(stdout);
        if (!read_line(buf, sizeof buf)) return 0;
        if (buf[0] == '\0') { *out = cur; return 1; }
        if (parse_double(buf, min, max, out) == 0) return 1;
        printf("  invalid: enter a number in [%g, %g]\n", min, max);
    }
}

static int ask_u64(const char *label, uint64_t cur, uint64_t *out)
{
    char buf[128];
    for (;;) {
        printf("%s [%llu]: ", label, (unsigned long long)cur);
        fflush(stdout);
        if (!read_line(buf, sizeof buf)) return 0;
        if (buf[0] == '\0') { *out = cur; return 1; }
        if (parse_u64(buf, out) == 0) return 1;
        printf("  invalid: enter a non-negative integer\n");
    }
}

static void print_config(const GAConfig *c)
{
    printf("Current configuration:\n");
    printf("  N (board size)        : %d (supported 1..%d)\n", c->n, NQ_MAX_N);
    printf("  population size       : %d\n", c->population_size);
    printf("  max generations       : %ld\n", c->max_generations);
    printf("  max fitness evals     : %ld\n", c->max_evaluations);
    printf("  selection             : %s (tournament size %d)\n", selection_name(c->selection), c->tournament_size);
    printf("  crossover probability : %g (order crossover)\n", c->crossover_prob);
    printf("  mutation              : %s, probability %g per offspring\n", mutation_name(c->mutation_op), c->mutation_prob);
    printf("  elite individuals     : %d\n", c->elite_count);
    printf("  random seed           : %llu\n", (unsigned long long)c->seed);
}

static void explain_special_n(int n)
{
    if (n == 1) printf("Note: N = 1 has the trivial solution [0].\n");
    else if (n == 2 || n == 3) printf("Note: N = %d has no solution (mathematically proven); a run will report that and not search.\n", n);
}

static int edit_config(GAConfig *cfg)
{
    GAConfig t = *cfg;
    char buf[64], err[160];
    long lv;
    double dv;

    if (!ask_long("Board size N", t.n, -1000000, 1000000, &lv)) return 0;
    t.n = (int)lv;
    if (!ask_long("Population size", t.population_size, -1000000, 100000000, &lv)) return 0;
    t.population_size = (int)lv;
    if (!ask_long("Max generations", t.max_generations, -1, 2000000000L, &lv)) return 0;
    t.max_generations = lv;
    if (!ask_long("Max fitness evaluations", t.max_evaluations, -1, 2000000000L, &lv)) return 0;
    t.max_evaluations = lv;
    for (;;) {
        printf("Selection (tournament/rank) [%s]: ", selection_name(t.selection));
        fflush(stdout);
        if (!read_line(buf, sizeof buf)) return 0;
        if (buf[0] == '\0' || parse_selection(buf, &t.selection) == 0) break;
        printf("  invalid: type tournament or rank\n");
    }
    if (!ask_long("Tournament size k", t.tournament_size, -1000000, 100000000, &lv)) return 0;
    t.tournament_size = (int)lv;
    if (!ask_double("Crossover probability", t.crossover_prob, -1e9, 1e9, &dv)) return 0;
    t.crossover_prob = dv;
    for (;;) {
        printf("Mutation operator (swap/inversion) [%s]: ", mutation_name(t.mutation_op));
        fflush(stdout);
        if (!read_line(buf, sizeof buf)) return 0;
        if (buf[0] == '\0' || parse_mutation(buf, &t.mutation_op) == 0) break;
        printf("  invalid: type swap or inversion\n");
    }
    if (!ask_double("Mutation probability (per offspring)", t.mutation_prob, -1e9, 1e9, &dv)) return 0;
    t.mutation_prob = dv;
    if (!ask_long("Elite individuals", t.elite_count, -1000000, 100000000, &lv)) return 0;
    t.elite_count = (int)lv;
    if (!ask_u64("Random seed", t.seed, &t.seed)) return 0;

    if (config_validate(&t, err, sizeof err) != 0) {
        printf("Configuration rejected, previous settings kept: %s\n", err);
        return 1;
    }
    *cfg = t;
    printf("Configuration accepted.\n");
    explain_special_n(cfg->n);
    return 1;
}

static void validate_typed_chromosome(void)
{
    char line[2048], msg[128], *p, *end;
    int genes[NQ_MAX_N + 1], n = 0;
    ValidationCode code;

    printf("Enter the chromosome as row numbers per column, separated by spaces\n(e.g. 1 3 0 2): ");
    fflush(stdout);
    if (!read_line(line, sizeof line)) return;
    p = line;
    for (;;) {
        long v;
        while (isspace((unsigned char)*p)) p++;
        if (*p == '\0') break;
        if (n >= NQ_MAX_N) { printf("Too many values (maximum %d).\n", NQ_MAX_N); return; }
        v = strtol(p, &end, 10);
        if (end == p || (*end != '\0' && !isspace((unsigned char)*end)) || v < -1000000 || v > 1000000) {
            printf("Not an integer near: '%.12s'\n", p);
            return;
        }
        genes[n++] = (int)v;
        p = end;
    }
    if (n == 0) { printf("Nothing entered.\n"); return; }
    code = validate_solution(genes, n, msg, sizeof msg);
    printf("Validator: %s - %s\n", code == VAL_OK ? "VALID SOLUTION" : "NOT A SOLUTION", msg);
    if (validate_permutation(genes, n, NULL, 0) == VAL_OK)
        printf("Diagonal conflicts (pairs): %d\n", count_conflicts(genes, n));
}

static void run_and_show(const GAConfig *cfg, int random_mode, RunResult *last, int *have_last)
{
    RunResult res;
    int rc = random_mode ? random_search_run(cfg, &res) : ga_run(cfg, &res);
    if (rc != 0) {
        printf("Run could not start: %s\n", res.message);
        run_result_free(&res);
        return;
    }
    result_print(&res, stdout);
    if (*have_last) run_result_free(last);
    *last = res;
    *have_last = 1;
}

static void export_log(const RunResult *last, int have_last)
{
    char path[256];
    if (!have_last || last->log_count == 0) {
        printf("No generation log available (run the GA first; the random baseline has no per-generation log).\n");
        return;
    }
    printf("CSV file name [results/last_run_log.csv]: ");
    fflush(stdout);
    if (!read_line(path, sizeof path)) return;
    if (path[0] == '\0') strcpy(path, "results/last_run_log.csv");
    if (log_write_csv(last, path) == 0) printf("Log written to %s (%zu rows).\n", path, last->log_count);
    else printf("Could not write '%s' (does the directory exist? is it writable?).\n", path);
}

static void batch_from_file(void)
{
    char path[256], err[256];
    ExperimentSpec spec;
    printf("Experiment file [experiments/quick_demo.cfg]: ");
    fflush(stdout);
    if (!read_line(path, sizeof path)) return;
    if (path[0] == '\0') strcpy(path, "experiments/quick_demo.cfg");
    experiment_spec_init(&spec);
    if (experiment_load(path, &spec, err, sizeof err) != 0) {
        printf("Invalid experiment file: %s\n", err);
    } else if (experiment_run(&spec, stdout, err, sizeof err) != 0) {
        printf("Experiment failed: %s\n", err);
    }
    experiment_spec_free(&spec);
}

int ui_interactive(void)
{
    GAConfig cfg;
    RunResult last;
    int have_last = 0;
    char buf[64];

    config_default(&cfg);
    memset(&last, 0, sizeof last);
    printf("N-Queens Genetic Algorithm Solver and Experimental Analysis Platform\n");
    for (;;) {
        printf("\n--- Menu ---\n"
               " 1) Configure parameters\n"
               " 2) Show configuration\n"
               " 3) Run genetic algorithm\n"
               " 4) Run random-search baseline\n"
               " 5) Validate a chromosome\n"
               " 6) Export last GA run log to CSV\n"
               " 7) Run batch experiment from file\n"
               " 0) Exit\n"
               "Choice: ");
        fflush(stdout);
        if (!read_line(buf, sizeof buf)) { printf("\n"); break; }
        if (strcmp(buf, "1") == 0) { if (!edit_config(&cfg)) break; }
        else if (strcmp(buf, "2") == 0) print_config(&cfg);
        else if (strcmp(buf, "3") == 0) run_and_show(&cfg, 0, &last, &have_last);
        else if (strcmp(buf, "4") == 0) run_and_show(&cfg, 1, &last, &have_last);
        else if (strcmp(buf, "5") == 0) validate_typed_chromosome();
        else if (strcmp(buf, "6") == 0) export_log(&last, have_last);
        else if (strcmp(buf, "7") == 0) batch_from_file();
        else if (strcmp(buf, "0") == 0) break;
        else printf("Unknown choice '%s'. Enter a number from the menu.\n", buf);
    }
    if (have_last) run_result_free(&last);
    return 0;
}

/* ---------------------------------------------------------------- */
/* command line                                                      */

static void usage(FILE *f)
{
    fprintf(f,
        "Usage:\n"
        "  nqueens                         interactive menu\n"
        "  nqueens run [options]           run the genetic algorithm\n"
        "  nqueens random [options]        run the random-search baseline\n"
        "  nqueens batch FILE [--output F] run a batch experiment (see experiments/*.cfg)\n"
        "  nqueens validate R0 R1 ... Rn   validate board[column]=row values\n"
        "  nqueens help\n"
        "Options for run/random:\n"
        "  --n N  --pop P  --gens G  --evals E  --sel tournament|rank  --k K\n"
        "  --pc X  --mut swap|inversion  --pm X  --elite E  --seed S  --log FILE.csv\n");
}

static int cli_options(int argc, char **argv, int start, GAConfig *cfg, const char **log_path)
{
    int i;
    long lv;
    double dv;
    for (i = start; i < argc; i++) {
        const char *opt = argv[i];
        const char *val = (i + 1 < argc) ? argv[i + 1] : NULL;
        if (val == NULL) { fprintf(stderr, "Option %s needs a value\n", opt); return -1; }
        if (strcmp(opt, "--n") == 0) { if (parse_long(val, -1000000, 1000000, &lv)) goto bad; cfg->n = (int)lv; }
        else if (strcmp(opt, "--pop") == 0) { if (parse_long(val, -1000000, 100000000, &lv)) goto bad; cfg->population_size = (int)lv; }
        else if (strcmp(opt, "--gens") == 0) { if (parse_long(val, -1, 2000000000L, &lv)) goto bad; cfg->max_generations = lv; }
        else if (strcmp(opt, "--evals") == 0) { if (parse_long(val, -1, 2000000000L, &lv)) goto bad; cfg->max_evaluations = lv; }
        else if (strcmp(opt, "--sel") == 0) { if (parse_selection(val, &cfg->selection)) goto bad; }
        else if (strcmp(opt, "--k") == 0) { if (parse_long(val, -1000000, 100000000, &lv)) goto bad; cfg->tournament_size = (int)lv; }
        else if (strcmp(opt, "--pc") == 0) { if (parse_double(val, -1e9, 1e9, &dv)) goto bad; cfg->crossover_prob = dv; }
        else if (strcmp(opt, "--mut") == 0) { if (parse_mutation(val, &cfg->mutation_op)) goto bad; }
        else if (strcmp(opt, "--pm") == 0) { if (parse_double(val, -1e9, 1e9, &dv)) goto bad; cfg->mutation_prob = dv; }
        else if (strcmp(opt, "--elite") == 0) { if (parse_long(val, -1000000, 100000000, &lv)) goto bad; cfg->elite_count = (int)lv; }
        else if (strcmp(opt, "--seed") == 0) { if (parse_u64(val, &cfg->seed)) goto bad; }
        else if (strcmp(opt, "--log") == 0) { *log_path = val; }
        else { fprintf(stderr, "Unknown option %s\n", opt); return -1; }
        i++;
        continue;
    bad:
        fprintf(stderr, "Invalid value '%s' for %s\n", val, opt);
        return -1;
    }
    return 0;
}

int ui_command_line(int argc, char **argv)
{
    const char *cmd = argv[1];

    if (strcmp(cmd, "help") == 0 || strcmp(cmd, "--help") == 0 || strcmp(cmd, "-h") == 0) {
        usage(stdout);
        return 0;
    }
    if (strcmp(cmd, "run") == 0 || strcmp(cmd, "random") == 0) {
        GAConfig cfg;
        RunResult res;
        const char *log_path = NULL;
        int random_mode = strcmp(cmd, "random") == 0, rc;
        config_default(&cfg);
        if (cli_options(argc, argv, 2, &cfg, &log_path) != 0) { usage(stderr); return 1; }
        rc = random_mode ? random_search_run(&cfg, &res) : ga_run(&cfg, &res);
        if (rc != 0) {
            fprintf(stderr, "Error: %s\n", res.message);
            run_result_free(&res);
            return 2;
        }
        result_print(&res, stdout);
        if (log_path != NULL) {
            if (res.log_count == 0) fprintf(stderr, "No generation log to write for this run.\n");
            else if (log_write_csv(&res, log_path) != 0) {
                fprintf(stderr, "Error: cannot write log '%s'\n", log_path);
                run_result_free(&res);
                return 1;
            } else printf("Log written to %s\n", log_path);
        }
        run_result_free(&res);
        return 0;
    }
    if (strcmp(cmd, "batch") == 0) {
        ExperimentSpec spec;
        char err[256];
        int rc = 0;
        /* exactly: batch FILE  or  batch FILE --output NAME (anything else is an error,
         * so a typo can never silently overwrite the file named inside FILE) */
        if (argc != 3 && !(argc == 5 && strcmp(argv[3], "--output") == 0)) {
            if (argc == 4 && strcmp(argv[3], "--output") == 0)
                fprintf(stderr, "Error: --output needs a file name\n");
            else if (argc > 3)
                fprintf(stderr, "Error: unexpected argument '%s'\n", argv[3]);
            usage(stderr);
            return 1;
        }
        experiment_spec_init(&spec);
        if (experiment_load(argv[2], &spec, err, sizeof err) != 0) {
            fprintf(stderr, "Error: %s\n", err);
            experiment_spec_free(&spec);
            return 2;
        }
        if (argc == 5) {
            char *dot;
            if (strlen(argv[4]) >= sizeof spec.output - 16) { fprintf(stderr, "Error: output name too long\n"); experiment_spec_free(&spec); return 1; }
            strcpy(spec.output, argv[4]);
            strcpy(spec.summary, spec.output);
            dot = strrchr(spec.summary, '.');
            if (dot != NULL && strchr(dot, '/') == NULL) *dot = '\0';
            strcat(spec.summary, "_summary.csv");
        }
        if (experiment_run(&spec, stdout, err, sizeof err) != 0) {
            fprintf(stderr, "Error: %s\n", err);
            rc = 2;
        }
        experiment_spec_free(&spec);
        return rc;
    }
    if (strcmp(cmd, "validate") == 0) {
        int genes[NQ_MAX_N + 1], n = 0, i;
        char msg[128];
        ValidationCode code;
        for (i = 2; i < argc; i++) {
            long v;
            if (n >= NQ_MAX_N) {
                fprintf(stderr, "Too many values (maximum board size %d)\n", NQ_MAX_N);
                return 1;
            }
            if (parse_long(argv[i], -1000000, 1000000, &v) != 0) {
                fprintf(stderr, "Invalid chromosome value '%s'\n", argv[i]);
                return 1;
            }
            genes[n++] = (int)v;
        }
        if (n == 0) { usage(stderr); return 1; }
        code = validate_solution(genes, n, msg, sizeof msg);
        printf("%s: %s\n", code == VAL_OK ? "VALID SOLUTION" : "NOT A SOLUTION", msg);
        return code == VAL_OK ? 0 : 3;
    }
    fprintf(stderr, "Unknown command '%s'\n", cmd);
    usage(stderr);
    return 1;
}
