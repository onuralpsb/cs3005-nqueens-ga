# N-Queens Genetic Algorithm Solver and Experimental Analysis Platform in C

**CS3005 Term Project – Project 3**
Onur Alp Sabuncu (230201045) · Tufan Efe Sezgin (230201010)

---

## 1. Introduction and requirements

The N-Queens problem asks for a placement of N queens on an N×N board such that no two queens attack each other. This project
implements, in C, a configurable genetic algorithm (GA) for N-Queens together with the infrastructure needed to evaluate it
scientifically. The assignment demands more than finding one 8-queens solution: the program must *validate solutions
independently*, *record the search process*, *compare configurations*, and *report unsuccessful runs honestly*.

The requirements, summarised, and where they are met:

| Area | Requirement | Where |
|---|---|---|
| Problem scope | N = 4, 8, 16, 32 (+ others in a documented range); permutation `board[column]=row`; shuffled initialisation; N=1 trivial, N=2,3 unsolvable, N≤0 invalid | `config.c`, `individual.c`, `ga.c` |
| Architecture | structures for individual / population / configuration / result; dynamic chromosomes; deep copies; separate modules | `types.h`, one `.c` per concern |
| Fitness | conflicts = pairs i<j with \|b[i]−b[j]\| = \|i−j\|; independent final validator | `individual.c`, `validator.c` |
| Selection | tournament (configurable size) and rank-based; no raw-conflict roulette | `selection.c` |
| Crossover | OX preserving permutations, worked example, probability, correct copying | `crossover.c` |
| Mutation | swap and inversion, per-offspring probability | `mutation.c` |
| Replacement | generational + elitism, odd populations, ownership | `ga.c` |
| Termination | solution / generation limit / evaluation budget; honest failure reports | `ga.c`, `result.c` |
| Logging | per-generation best/avg/worst, cumulative evaluations, CSV | `logger.c` |
| Baseline | random search, same chromosome and validator | `ga.c` |
| Batch mode | sizes, repetitions, seeds, configurations, budget, output file; reproducible | `experiment.c` |
| Experiment | configurations A–D vs. random search, N = 4,8,16,32, ≥10 seeds, same budgets | Section 6–7 |
| Tests | ≥15 documented tests incl. the 15 listed examples | Section 5 |

## 2. Problem model

**Representation.** A chromosome is an integer array `board[0..N-1]` where `board[c]` is the row of the queen in column `c`.
Every chromosome is a permutation of 0..N−1, so rows and columns never clash and only *diagonal* conflicts remain.
The search space has N! points instead of N^N.

**Initial population.** Each individual starts as the identity permutation and is shuffled with the Fisher–Yates algorithm
(`individual_shuffle`). We never draw an independent random row per column, which would produce duplicates.

**Special cases.** N = 1 has the trivial solution `[0]` (found by the normal code path). N = 2 and N = 3 provably have no
solution, so the program answers "no solution exists (proved mathematically, not a search failure)" and does not search.
N ≤ 0 or N > 200 is rejected as invalid configuration. The supported range is 1..200 (limited by the *O(N²)* evaluation and fixed
stack tables in the validator).

**Fitness.** `count_conflicts` counts pairs i<j with `|board[i]-board[j]| == j-i`; each pair is counted once. Lower is better,
0 means a solution. Hand-checked values: `[1,3,0,2]` → 0, `[0,1,2,3]` → 6 (all pairs share the main diagonal),
`[0,2,1,3]` → 2 (pairs (0,3) and (1,2)).

**Independent validator.** `validate_solution` checks range, duplicates, one queen per column (array length = N) and diagonals.
It deliberately uses a different method from the fitness function — *occupancy tables* for the `row+col` and `row−col`
diagonal families instead of pairwise comparison — and never reads a stored fitness value. Every evaluation that yields zero
conflicts is validated, and `result_finalize` validates the best chromosome once more before a run is reported as successful.

## 3. Architecture and data structures

```
 main.c ─ ui.c ─┬─ ga.c ───────┬─ selection.c  (tournament, rank)
                │              ├─ crossover.c  (OX)
                │              ├─ mutation.c   (swap, inversion)
                │              ├─ individual.c (chromosome, fitness) ── rng.c
                │              └─ result.c ── validator.c  (budgeted evaluation, reporting)
                ├─ experiment.c ── stats.c      (batch mode, summaries)
                └─ logger.c                      (CSV)
```
User interaction (`ui.c`), core processing (`ga.c` and operators) and file handling (`logger.c`, `experiment.c`) are separate;
every operator is a plain function that the tests call without the menu.

* `GAConfig` – board size, population size, maximum generations, maximum evaluations, selection method, tournament size,
  crossover probability, mutation operator and probability, elite count, seed.
* `Individual` – `int *genes` (heap, owned exclusively), `n`, cached `conflicts` (−1 = not evaluated).
* `Population` – array of `Individual`. The GA uses two populations (`cur`, `nxt`) and swaps them, so parents are never
  overwritten while still needed.
* `RunResult` – configuration copy, found/validated flags, termination reason, best chromosome, best conflicts,
  generations, evaluations, elapsed time, and a dynamic array of `GenerationStat`.

**Memory ownership.** `individual_copy` is a deep copy into pre-allocated storage; children produced by crossover are written into
separate buffers (`c1`, `c2`) and copied into the next population only after evaluation. Tests TC07 and TC10 verify that
editing a child never changes a parent. Every `malloc`/`calloc`/`realloc` result is checked, error paths use a single cleanup
label, and `leaks --atExit` reports 0 leaks for the CLI and the test suite.

**Random numbers.** Instead of `rand()` we use xoshiro256** seeded through splitmix64 (`rng.c`), with an unbiased bounded-integer
function. A seed therefore yields the same sequence on every platform and compiler, which is what makes experiments
reproducible. Nothing in the algorithm is seeded from the clock.

## 4. Algorithms

**4.1 Tournament selection.** Draw *k* individuals uniformly with replacement and return the one with the fewest conflicts
(ties: the first drawn). Better individuals win more often, but a weak individual wins whenever all drawn competitors are at
least as weak: with a population of 10 and k=3 the worst member is chosen with probability (1/10)³ = 0.1 % (TC15: 115 of
100,000 draws; the best member is chosen 26.9 %, theory 27.1 %).

**4.2 Rank-based selection (linear).** Members are sorted by conflicts (ties by index). The member at rank *r* (0 = best) gets
weight *size − r*, so P(r) = (size − r) / (size(size+1)/2). The best individual is `size` times likelier than the worst, but the worst keeps a
positive probability 2/(size(size+1)). Raw conflict counts are never used as roulette weights. Because only the *order*
matters, a few very bad individuals do not distort the probabilities. TC16 checks that probabilities sum to 1 and
that observed frequencies match (best 19,972 vs. ≈20,000 expected; worst 2,066 vs. ≈2,000).

**4.3 Order crossover (OX).** Two cut points a ≤ b are drawn; child 1 inherits `p1[a..b]` at the same positions; the remaining
positions are filled, starting after `b` and wrapping, with the genes of `p2` in the order they appear in `p2` starting after `b`,
skipping genes already present. Worked example (also asserted in TC08):

```
p1 = [3 5 0 2 7 1 6 4]   p2 = [2 6 4 0 1 7 3 5]   cuts a=2, b=4
child1 keeps p1[2..4] = [0 2 7]  ->  [_ _ 0 2 7 _ _ _]
p2 read from position 5, wrapping: 7 3 5 2 6 4 0 1 ; skip {7,2,0} -> 3 5 6 4 1
written from position 5, wrapping:  child1 = [4 1 0 2 7 3 5 6]
child2 (roles swapped)                       = [2 7 4 0 1 6 3 5]
```
The children are permutations by construction. With probability 1 − pc (or when N < 2) the parents are copied. The random
number for the probability test is always drawn, so the random stream does not depend on the outcome.

**4.4 Mutation.** Probability is *per offspring*: with probability *pm* the chosen operator is applied once. *Swap* chooses two
distinct positions uniformly (second index drawn from the remaining N−1) and exchanges them. *Inversion* chooses two distinct
positions, orders them i<j and reverses the segment `genes[i..j]`. Both preserve permutations (TC11–TC14).

**4.5 Replacement and elitism.** The GA is generational. Generation 0 is the shuffled initial population. For each next generation
the `elite_count` best individuals are deep-copied unchanged into the new population (ties broken by index); the remaining
slots are filled by offspring: two parents are selected, crossed, mutated, and each child is evaluated and copied in. For an odd
number of free slots the last pair contributes only its first child (the second is discarded unevaluated), so odd population sizes work
(TC23: population 7, elite 2, 3 generations → exactly 7 + 3×5 = 22 evaluations). Elites keep their cached fitness; every
offspring costs exactly one evaluation, including offspring that are copies of a parent.

**4.6 Budget and termination.** `result_evaluate` refuses to evaluate once `evaluations == max_evaluations` and tells the
caller, so the budget is exact even in the middle of a generation (TC27: 1,234 of 1,234; TC28: budget 40 < population 100).
The search stops immediately when a validated solution is found, so *evaluations to first solution* is exact. Precedence when
several limits hit together: solution > generation limit > evaluation budget.
`generations` in the result is the index of the generation in which the search ended (0 = initial population). An interrupted
generation is logged with statistics over the members built so far.

**4.7 Outcome reporting.** A run prints: solution found or not, termination reason, best chromosome, best conflict count,
generations, evaluations, elapsed time, configuration and seed, and a board (full board for N ≤ 32, coordinate list always).
An unsuccessful run is labelled *"UNSUCCESSFUL SEARCH under the specified limits. This does not prove that no solution exists."*

**4.8 Progress logging.** Each generation adds a row (generation, best, average, worst conflicts, cumulative evaluations);
`log_write_csv` writes `<file>.tmp` and renames it, so a failed write cannot leave a truncated file.

**4.9 Random-search baseline.** Shuffle a permutation, evaluate it through the same budgeted evaluation and validator, keep the best,
repeat until a solution or the budget. Its generator is seeded with `seed XOR constant`: with the same seed the GA's *initial
population* would otherwise be exactly the first 100 random-search samples (a flaw we saw in the first pilot, see 6.4).

**4.10 Batch mode.** `experiments/*.cfg` specifies sizes, per-size budgets, repetitions, a seed rule (`base_seed + i`) or an explicit
seed list, named GA configurations, the baseline switch and the output file. Raw rows are written for every run; the summary
(success rate, mean/SD/median/IQR of evaluations over successful runs, mean time, mean final conflicts of unsuccessful runs)
is computed in C (`stats.c`). Outputs are written to temporary files and renamed on success.

## 5. Correctness testing

45 documented tests (`docs/test_results.md`, all pass) cover normal, boundary and invalid cases. The 15 required examples are
all included: known valid chromosome (TC01), known conflicts (TC02–03), duplicate / out-of-range values (TC04–05),
initialisation (TC06), crossover validity over 54,000 random crossovers (TC09), mutation validity (TC12), mutation probability 0
(TC13), crossover probability 0 (TC10), odd populations (TC23), invalid parameters (TC18, TC22, TC40–45), elitism (TC24),
reproducibility (TC25, TC26, TC39), termination at the budget (TC27–29), correct failure reporting (TC30) and validation of every claimed solution
(TC31). Randomised operators are checked by invariants over thousands of generated cases instead of a single example.

Further verification: the whole suite passes under AddressSanitizer/UBSan; `leaks` reports no leaks; `-Werror` compilation is clean;
and `scripts/verify_results.py`, a separate Python implementation, re-checks all 600 raw experiment rows (470 claimed solutions,
0 problems). Two bugs were found by this process: a test that compared padded structs with `memcmp` (failed only under ASan),
and the correlated random streams of GA and baseline described in 6.4.

## 6. Experimental design

### 6.1 Research question and hypotheses
*How do the selection method and the mutation rate influence the success and search effort of a GA for N-Queens?*
Hypotheses were written before the main run (`docs/experiment_plan.md`):
**H1** for N=4,8 random search is as good as the GA, for N≥16 the GA has a clearly higher success rate and needs fewer
evaluations; **H2** tournament selection (k=3) is stronger than linear rank selection, so A needs fewer evaluations than B (risk: loss of diversity on large boards);
**H3** order crossover provides little novelty, so success rises with the mutation rate: D ≥ A ≥ C.

### 6.2 Conditions
| Config | Selection | Mutation | Mutation probability |
|---|---|---|---|
| A | tournament (k=3) | swap | 0.10 (baseline) |
| B | rank | swap | 0.10 |
| C | tournament | swap | 0.02 |
| D | tournament | swap | 0.30 |
| RANDOM | random search | – | – |

Fixed for all GA configurations: population 100, OX with pc = 0.9, elite 2. Board sizes 4, 8, 16, 32. **30 runs** per
method and size (seeds 1000–1029, identical for all methods; the assignment requires ≥ 10). Evaluation budgets, identical for all
methods at a given N: 2,000 (N=4), 20,000 (N=8), 200,000 (N=16), 1,000,000 (N=32). Because configurations share seeds, A–D start
from the *same initial population*, which makes the comparison paired at the start.

### 6.3 Measurements
Success (validated solution within the budget); evaluations to first solution (successful runs); final best conflict count
(unsuccessful runs); wall-clock time; generations. Variation: sample standard deviation and inter-quartile range (IQR). All means of
evaluations are computed **over successful runs only** and are therefore always shown with the success rate.
Supplementary (computed in Python, outside the required C processing): Wilson 95 % intervals and Fisher exact tests on success counts.

### 6.4 Calibration pilot and design correction
A pilot (`experiments/pilot.cfg`, 3 runs, seeds 900000+, not reused) was used to select budgets. It also showed that, with equal seeds, the
random-search samples coincided with the GA's initial population, so N=4 and N=8 results were identical for every
method. We fixed this by decorrelating the baseline's stream; the first pilot output is preserved as
`results/pilot_v1_correlated_streams_*`. **We saw the pilot results before freezing the main configuration**; the
pilot (3 runs) is not used as evidence.

## 7. Results

Raw data: `results/main_raw.csv` (600 rows); summary computed by the program: `results/main_raw_summary.csv`.
Times are on one Apple-silicon Mac, single thread, `-O2`.

**Table 1 – Success rate, and evaluations to first solution over successful runs only.**
(mean ± SD, median [IQR]; "—" = no successful run.)

| N | Method | Success | Mean ± SD of evals (successful runs only) | Median [IQR] (successful only) | Final best conflicts, unsuccessful runs (mean) | Mean time / run |
|---|---|---|---|---|---|---|
| 4 | A, B, C, D | 30/30 | 11.8 ± 10.0 | 7.5 [11.3] | — | <0.01 ms |
| 4 | RANDOM | 30/30 | 10.6 ± 8.2 | 10.0 [12.8] | — | <0.01 ms |
| 8 | A | 30/30 | 369 ± 409 | 288 [368] | — | 0.07 ms |
| 8 | B | 30/30 | 261 ± 233 | 197 [247] | — | 0.06 ms |
| 8 | C | 30/30 | 388 ± 710 | 246 [358] | — | 0.07 ms |
| 8 | D | 30/30 | 245 ± 220 | 212 [227] | — | 0.05 ms |
| 8 | RANDOM | 30/30 | 556 ± 502 | 356 [608] | — | 0.05 ms |
| 16 | A | 20/30 (0.67) | 39,149 ± 56,782 | 4,968 [81,254] | 1.00 | 18.9 ms |
| 16 | B | 26/30 (0.87) | 48,565 ± 55,308 | 21,199 [57,282] | 1.00 | 22.2 ms |
| 16 | C | 9/30 (0.30) | 7,509 ± 7,516 | 3,822 [11,581] | 1.10 | 26.7 ms |
| 16 | D | 27/30 (0.90) | 18,246 ± 39,134 | 3,015 [11,099] | 1.00 | 8.2 ms |
| 16 | RANDOM | 7/30 (0.23) | 82,907 ± 57,444 | 83,142 [59,409] | 1.00 | 33.2 ms |
| 32 | A | 24/30 (0.80) | 267,064 ± 270,619 | 109,116 [458,535] | 1.00 | 220 ms |
| 32 | B | 16/30 (0.53) | 367,144 ± 240,731 | 356,008 [284,174] | 1.00 | 432 ms |
| 32 | C | 13/30 (0.43) | 145,486 ± 240,029 | 42,942 [49,355] | 1.24 | 324 ms |
| 32 | D | 28/30 (0.93) | 165,140 ± 265,138 | 47,556 [173,857] | 1.00 | 122 ms |
| 32 | RANDOM | 0/30 (0.00) | — | — | 5.13 | 597 ms |

For N=4 all four GA configurations give identical numbers: every run is solved while the shared initial population is being
evaluated, before any selection, crossover or mutation can matter. For N=8, 9 of the 30 runs of every GA configuration end inside generation 0 (identical first quartile 85.25 for A–D), i.e. they are effectively random sampling.

![Success rate](figures/fig_success_rate.png)

*Figure 1 – Success rate within the budget, 30 runs per bar, Wilson 95 % intervals.*

**Table 2 – Fisher exact tests on success counts** (two-sided, supplementary; `results/main_fisher_tests.md`).

| N | Comparison | Successes | p |
|---|---|---|---|
| 16 | A vs B (selection) | 20/30 vs 26/30 | 0.125 |
| 16 | A vs C (pm 0.10 vs 0.02) | 20/30 vs 9/30 | 0.009 |
| 16 | A vs D (pm 0.10 vs 0.30) | 20/30 vs 27/30 | 0.058 |
| 16 | C vs D | 9/30 vs 27/30 | < 0.001 |
| 16 | A vs RANDOM | 20/30 vs 7/30 | 0.002 |
| 32 | A vs B (selection) | 24/30 vs 16/30 | 0.054 |
| 32 | A vs C | 24/30 vs 13/30 | 0.007 |
| 32 | A vs D | 24/30 vs 28/30 | 0.254 |
| 32 | C vs D | 13/30 vs 28/30 | < 0.001 |
| 32 | A vs RANDOM | 24/30 vs 0/30 | < 0.001 |

With 12 tests and no correction for multiple comparisons, p-values around 0.05 are indicative only.

![Evaluations to first solution](figures/fig_evals_boxplot.png)

*Figure 2 – Evaluations to first solution, successful runs only (the number of runs behind each box is printed under its label).*

![Convergence N=16](figures/fig_convergence_N16.png)

![Convergence N=32](figures/fig_convergence_N32.png)

*Figures 3–4 – Best conflicts versus cumulative evaluations for ten seeds (1000–1009). Each thin line ends where its run ends
(circle = solution found, cross = budget exhausted); runs are **never extended with zeros**. The thick line is the median over the
runs still running at that point and is drawn only while at least three runs remain, so it ends earlier than the longest run and
slightly flatters later values, because successful runs leave the median instead of being counted as 0.*

## 8. Discussion

**GA versus random search (H1).** For N=4 random search and GA are indistinguishable, as predicted (2 of 24 permutations are solutions). For N=8
we predicted that random search would be at least as good; instead every GA configuration needed fewer evaluations on average (245–388 vs. 556;
medians 197–288 vs. 356) – descriptively; we did not test it – although a large part of the GA's work at N=8 is its random
initial population. The second part of H1 is supported: at N=16 the GA configurations solved 20–27 of 30 runs versus 7 of 30 for random search
(A vs. RANDOM p = 0.002), and at N=32 random search never succeeded (0/30; its best result averaged 5.13 conflicts) while A and D solved 24 and 28 runs. The
exception is the lowest mutation rate C at N=16, which (9/30) is hardly better than random search (7/30; not tested formally).
**Effect of N:** success rates fall and effort rises with N, but not monotonically in the GA configurations (D: 0.90 at N=16, 0.93 at N=32) because the budgets
differ per N (1,000,000 at N=32 vs. 200,000 at N=16) and were set to leave room for success. Success rates across N are therefore not
comparable as "difficulty". Unsuccessful GA runs ended on average only 1.0–1.2 conflicts short of a solution at both sizes (Table 1): they stall on a near-solution plateau
rather than far from a solution, whereas unsuccessful random-search runs at N=32 ended at 5.13 conflicts.

**Mutation rate (H3).** Supported for success: D ≥ A ≥ C at both sizes (N=16: 0.90 / 0.67 / 0.30; N=32: 0.93 / 0.80 / 0.43). A vs. C is significant at both sizes
(p = 0.009 and 0.007) and C vs. D clearly (p < 0.001); A vs. D is *not* significant with 30 runs (p = 0.058, 0.254) and shows only a trend.
D also had the smallest median effort (N=16: 3,015 vs. 4,968 for A; N=32: 47,556 vs. 109,116) and the lowest mean time per run, because its runs end early.
Careful reading is needed: **C's lower mean evaluations among successful runs (7,509 at N=16; 145,486 at N=32) is a survivorship effect.** C succeeds only
in the runs that got lucky early (9 and 13 runs), while its other runs consume the whole budget and are excluded from that mean. The success rate is the
primary measure; evaluation statistics over successful runs must be read together with it. We did not test mutation rates above 0.30, so the optimum is unknown.

**Selection method (H2).** Only partly supported, and not conclusively. Among successful runs the tournament configuration A had a lower median effort than rank selection B at N=16 (4,968 vs. 21,199) and
N=32 (109,116 vs. 356,008), but at N=16 B had the *higher* success rate (0.87 vs. 0.67, p = 0.125) and at N=8 B was faster (261 vs. 369). At N=32 A was
more successful (0.80 vs. 0.53, p = 0.054). A plausible reading is that stronger selection pressure speeds up successful runs but can trap some runs
(A's failures at N=16), while the gentler rank weights keep diversity; the data cannot separate these mechanisms and the medians compare different subsets of runs. With 30 runs per cell we
can only say that neither selection method dominates; the tournament advantage at N=32 is suggestive.

**Run time.** Time per run is dominated by the number of evaluations (O(N²) per evaluation); the baseline needs about 0.6 µs per evaluation at N=32, and the GA's cost per evaluation is similar (e.g. B: about 0.7 µs).
Time therefore mostly mirrors effort and success (successful early stops are cheap).

## 9. Limitations

* 30 runs per cell and one population size, one crossover operator, one crossover rate and three mutation rates; the conclusions apply only to these
  settings. Mutation rates above 0.30, other tournament sizes, and the inversion operator were not evaluated.
* Success rates depend on the chosen budgets, which came from a 3-run pilot we looked at before freezing the configuration. Budgets differ per N, so
  cross-N comparisons of success rates are not like-for-like.
* Means over successful runs ignore failed runs and are biased (survivorship); we report medians, IQR, the success rate and final conflicts together.
* Multiple comparisons are not corrected; Fisher/Wilson numbers are supplementary and computed in Python.
* The fitness function is O(N²); we did not optimise it (incremental conflict updates would permit much larger N).
* Timings come from one machine and one build. Reproducibility of *behaviour* (not time) was verified on that one platform only (TC25, TC39); the PRNG is
  integer-based, so other platforms are expected to agree, but we did not test this.
* The demonstration video, being a recording, is not part of the repository.

## 10. Individual contributions

See `docs/contributions_and_ai_statement.md` for the contribution table (module, main contributor, reviewer, evidence) and the AI-use statement.
The suggested split of the assignment (Student A: representation, initialisation, fitness, selection, validator; Student B: crossover, mutation,
replacement, logging, batch experiments; both: GA integration, baseline, tests, analysis, demonstration) is used as the plan; the table must be
confirmed by the two students against what each actually did.

## Appendix A – Reproduction commands
```
make && make test
./build/nqueens batch experiments/main.cfg
sh scripts/make_convergence_logs.sh
python3 scripts/verify_results.py results/main_raw.csv
python3 scripts/plot_results.py
```

## Appendix B – Configuration used for the main experiment
`experiments/main.cfg`: sizes 4,8,16,32; budgets 2,000 / 20,000 / 200,000 / 1,000,000; 30 repetitions; base seed 1000;
population 100; tournament size 3; crossover 0.9; elite 2; configurations A–D as in Section 6.2; random baseline on.
