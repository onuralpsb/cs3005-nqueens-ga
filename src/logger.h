/* logger.h - CSV export of the per-generation progress log. */
#ifndef NQ_LOGGER_H
#define NQ_LOGGER_H

#include "types.h"

/* Writes generation,best_conflicts,avg_conflicts,worst_conflicts,
 * cumulative_evaluations. Written to <path>.tmp then renamed, so a failed
 * write never leaves a truncated file. 0 on success, -1 on any I/O error.
 *
 * One row per generation actually reached; nothing is written after the run
 * stops. If the run stops inside a generation (solution found or budget
 * exhausted), that last row describes only the members produced so far
 * (elites + evaluated offspring), not a full population. */
int log_write_csv(const RunResult *res, const char *path);

#endif
