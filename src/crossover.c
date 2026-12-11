#include "crossover.h"

#include <string.h>

static void ox_child(const int *keep, const int *fill, int *child, int n, int a, int b)
{
    unsigned char used[NQ_MAX_N];
    int i, pos, k, g;

    memset(used, 0, sizeof used);
    for (i = a; i <= b; i++) {
        child[i] = keep[i];
        used[keep[i]] = 1;
    }
    pos = (b + 1) % n;
    for (k = 0; k < n; k++) {
        g = fill[(b + 1 + k) % n];
        if (!used[g]) {
            child[pos] = g;
            used[g] = 1;
            pos = (pos + 1) % n;
        }
    }
}

void order_crossover_cuts(const int *p1, const int *p2, int *c1, int *c2,
                          int n, int a, int b)
{
    ox_child(p1, p2, c1, n, a, b);
    ox_child(p2, p1, c2, n, a, b);
}

void crossover_apply(const Individual *p1, const Individual *p2,
                     Individual *c1, Individual *c2, double prob, Rng *rng)
{
    int n = p1->n;
    double r = rng_double(rng);

    if (r < prob && n >= 2) {
        int a = rng_int(rng, n);
        int b = rng_int(rng, n);
        if (a > b) { int t = a; a = b; b = t; }
        order_crossover_cuts(p1->genes, p2->genes, c1->genes, c2->genes, n, a, b);
    } else {
        memcpy(c1->genes, p1->genes, (size_t)n * sizeof *c1->genes);
        memcpy(c2->genes, p2->genes, (size_t)n * sizeof *c2->genes);
    }
    c1->conflicts = -1;
    c2->conflicts = -1;
}
