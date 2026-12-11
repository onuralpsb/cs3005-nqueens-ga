#include "individual.h"

#include <stdlib.h>
#include <string.h>

int individual_init(Individual *ind, int n)
{
    int i;
    ind->genes = NULL;
    ind->n = 0;
    ind->conflicts = -1;
    if (n < 1) return -1;
    ind->genes = malloc((size_t)n * sizeof *ind->genes);
    if (ind->genes == NULL) return -1;
    for (i = 0; i < n; i++) ind->genes[i] = i;
    ind->n = n;
    return 0;
}

void individual_free(Individual *ind)
{
    free(ind->genes);
    ind->genes = NULL;
    ind->n = 0;
    ind->conflicts = -1;
}

void individual_copy(Individual *dst, const Individual *src)
{
    memcpy(dst->genes, src->genes, (size_t)src->n * sizeof *src->genes);
    dst->conflicts = src->conflicts;
}

void individual_shuffle(Individual *ind, Rng *rng)
{
    int i, j, tmp;
    for (i = 0; i < ind->n; i++) ind->genes[i] = i;
    for (i = ind->n - 1; i > 0; i--) {
        j = rng_int(rng, i + 1);
        tmp = ind->genes[i];
        ind->genes[i] = ind->genes[j];
        ind->genes[j] = tmp;
    }
    ind->conflicts = -1;
}

int count_conflicts(const int *genes, int n)
{
    int i, j, d, c = 0;
    for (i = 0; i < n; i++) {
        for (j = i + 1; j < n; j++) {
            d = genes[i] - genes[j];
            if (d < 0) d = -d;
            if (d == j - i) c++;
        }
    }
    return c;
}

void individual_evaluate(Individual *ind)
{
    ind->conflicts = count_conflicts(ind->genes, ind->n);
}

int population_init(Population *pop, int size, int n)
{
    int i;
    pop->members = NULL;
    pop->size = 0;
    if (size < 1) return -1;
    pop->members = calloc((size_t)size, sizeof *pop->members);
    if (pop->members == NULL) return -1;
    for (i = 0; i < size; i++) {
        if (individual_init(&pop->members[i], n) != 0) {
            while (i-- > 0) individual_free(&pop->members[i]);
            free(pop->members);
            pop->members = NULL;
            return -1;
        }
    }
    pop->size = size;
    return 0;
}

void population_free(Population *pop)
{
    int i;
    if (pop->members == NULL) return;
    for (i = 0; i < pop->size; i++) individual_free(&pop->members[i]);
    free(pop->members);
    pop->members = NULL;
    pop->size = 0;
}

static int cmp_ll(const void *a, const void *b)
{
    long long x = *(const long long *)a, y = *(const long long *)b;
    return (x > y) - (x < y);
}

int population_rank_order(const Population *pop, int *order)
{
    int i;
    long long *keys = malloc((size_t)pop->size * sizeof *keys);
    if (keys == NULL) return -1;
    /* key = conflicts * size + index  => sort by conflicts, then index */
    for (i = 0; i < pop->size; i++)
        keys[i] = (long long)pop->members[i].conflicts * pop->size + i;
    qsort(keys, (size_t)pop->size, sizeof *keys, cmp_ll);
    for (i = 0; i < pop->size; i++) order[i] = (int)(keys[i] % pop->size);
    free(keys);
    return 0;
}
