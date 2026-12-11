#include "selection.h"

#include <stdlib.h>

#include "individual.h"

int selector_init(Selector *sel, const GAConfig *cfg)
{
    sel->method = cfg->selection;
    sel->tournament_size = cfg->tournament_size;
    sel->size = cfg->population_size;
    sel->order = NULL;
    sel->cum = NULL;
    if (sel->method == SEL_RANK) {
        sel->order = malloc((size_t)sel->size * sizeof *sel->order);
        sel->cum = malloc((size_t)sel->size * sizeof *sel->cum);
        if (sel->order == NULL || sel->cum == NULL) {
            selector_free(sel);
            return -1;
        }
    }
    return 0;
}

void selector_free(Selector *sel)
{
    free(sel->order);
    free(sel->cum);
    sel->order = NULL;
    sel->cum = NULL;
}

double rank_probability(int size, int rank)
{
    double total = (double)size * (size + 1) / 2.0;
    return (double)(size - rank) / total;
}

int selector_prepare(Selector *sel, const Population *pop)
{
    int i;
    double acc = 0.0;
    if (sel->method != SEL_RANK) return 0;
    if (population_rank_order(pop, sel->order) != 0) return -1;
    for (i = 0; i < sel->size; i++) {
        acc += (double)(sel->size - i);
        sel->cum[i] = acc;
    }
    return 0;
}

int selector_select(const Selector *sel, const Population *pop, Rng *rng)
{
    int i;
    if (sel->method == SEL_TOURNAMENT) {
        int best = rng_int(rng, pop->size);
        for (i = 1; i < sel->tournament_size; i++) {
            int cand = rng_int(rng, pop->size);
            if (pop->members[cand].conflicts < pop->members[best].conflicts) best = cand;
        }
        return best;
    } else {
        double u = rng_double(rng) * sel->cum[sel->size - 1];
        for (i = 0; i < sel->size; i++)
            if (u < sel->cum[i]) return sel->order[i];
        return sel->order[sel->size - 1];
    }
}
