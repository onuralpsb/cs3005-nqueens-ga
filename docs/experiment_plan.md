# Experimental plan (written before the main run)

## Research question
How do the **selection method** and the **mutation rate** influence the success and the
search effort of a genetic algorithm for N-Queens?

## Hypotheses
The hypotheses come from the algorithm design, not from the main results.

* **H1 (GA vs. random search).** For small boards (N = 4, 8) a random permutation is a
  solution with non-negligible probability (N=8: 92 solutions among 40,320 permutations,
  about 0.23 %), so random search will be as good as or better than the GA. For N >= 16 the
  solution density collapses and the GA will have a clearly higher success rate and need
  fewer evaluations.
* **H2 (selection).** Tournament selection (k=3) applies stronger selection pressure than the
  linear rank scheme (weights N-r), so configuration A will reach a solution with fewer
  evaluations than B. Risk: stronger pressure also reduces diversity, which may hurt on larger boards.
* **H3 (mutation rate).** Order crossover mostly recombines existing gene orders; mutation is the
  main source of new diagonal arrangements. A very low rate (C, 0.02) will stall, and a higher
  rate (D, 0.30) will perform best up to some point, so we expect success D >= A >= C.

## Variables
| Kind | Variable | Values |
|---|---|---|
| Independent | selection method | tournament (k=3), rank (linear) |
| Independent | mutation probability (per offspring) | 0.02 (C), 0.10 (A, B), 0.30 (D) |
| Independent | board size N | 4, 8, 16, 32 |
| Independent | algorithm | GA vs. random search |
| Controlled | population 100, crossover = OX with p = 0.9, mutation operator = swap, elite = 2, tournament size 3 | fixed |
| Controlled | evaluation budget per N | 4: 2,000; 8: 20,000; 16: 200,000; 32: 1,000,000 (same for every method) |
| Controlled | seeds | 1000..1029 (30 per method and N); identical across methods |

## Comparison conditions
| Name | Selection | Mutation | pm |
|---|---|---|---|
| A | tournament | swap | 0.10 (baseline) |
| B | rank | swap | 0.10 |
| C | tournament | swap | 0.02 |
| D | tournament | swap | 0.30 |
| RANDOM | - (random permutations) | - | - |

A vs. B isolates the selection method; A vs. C vs. D isolates the mutation rate.

## Budget calibration (pilot)
Budgets were chosen from a pilot (`experiments/pilot.cfg`, 3 runs, seeds 900000..900002, never reused
in the main experiment; raw files `results/pilot_*`). The pilot showed that N=32 needs up to ~10^6
evaluations (about 0.5 s per exhausted run), so budgets were set to leave room for success at every N while
keeping the full experiment under about a minute. **We had seen the pilot results before freezing the main
configuration. The pilot used only 3 runs per cell and is not used as evidence.**
A pilot also exposed a design flaw: with identical seeds the random search used the same random numbers
as the GA's initial population. The random baseline now XORs a constant into the seed so its stream is independent.
The first pilot is kept as `results/pilot_v1_correlated_streams_*`.

## Measurements (per run)
success (validated solution found), evaluations to first solution (successful runs), final best conflict
count (unsuccessful runs), wall-clock time, generations, best chromosome, seed.
Summaries per (method, N): success rate, mean / SD / median / IQR of evaluations over **successful runs only**
(always reported with the success rate), mean time, mean final best conflicts over unsuccessful runs.

## Reproducibility
`./build/nqueens batch experiments/main.cfg` regenerates `results/main_raw.csv` and
`results/main_raw_summary.csv`. Identical files are produced on the same platform apart from the `time_sec` column.
