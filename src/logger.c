#include "logger.h"

#include <stdio.h>

int log_write_csv(const RunResult *res, const char *path)
{
    char tmp[512];
    FILE *f;
    size_t i;
    int ok = 1;

    if (snprintf(tmp, sizeof tmp, "%s.tmp", path) >= (int)sizeof tmp) return -1;
    f = fopen(tmp, "w");
    if (f == NULL) return -1;
    fputs("generation,best_conflicts,avg_conflicts,worst_conflicts,cumulative_evaluations\n", f);
    for (i = 0; i < res->log_count; i++) {
        const GenerationStat *s = &res->log[i];
        if (fprintf(f, "%ld,%d,%.4f,%d,%ld\n", s->generation, s->best_conflicts,
                    s->avg_conflicts, s->worst_conflicts, s->cumulative_evaluations) < 0)
            ok = 0;
    }
    if (ferror(f)) ok = 0;
    if (fclose(f) != 0) ok = 0;
    if (!ok) { remove(tmp); return -1; }
    if (rename(tmp, path) != 0) { remove(tmp); return -1; }
    return 0;
}
