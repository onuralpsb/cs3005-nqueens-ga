#include "mutation.h"

void mutate_swap_at(int *genes, int i, int j)
{
    int t = genes[i];
    genes[i] = genes[j];
    genes[j] = t;
}

void mutate_inversion_at(int *genes, int i, int j)
{
    while (i < j) {
        mutate_swap_at(genes, i, j);
        i++;
        j--;
    }
}

int mutation_apply(Individual *ind, MutationOperator op, double prob, Rng *rng)
{
    int n = ind->n, i, j;
    double r = rng_double(rng);

    if (!(r < prob) || n < 2) return 0;
    i = rng_int(rng, n);
    j = rng_int(rng, n - 1);
    if (j >= i) j++;                    /* j != i, uniform over the others */
    if (op == MUT_INVERSION) {
        if (i > j) { int t = i; i = j; j = t; }
        mutate_inversion_at(ind->genes, i, j);
    } else {
        mutate_swap_at(ind->genes, i, j);
    }
    ind->conflicts = -1;
    return 1;
}
