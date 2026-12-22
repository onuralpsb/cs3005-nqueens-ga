# N-Queens Genetic Algorithm Solver and Experimental Analysis Platform (C)

CS3005 term project (Project 3). Authors: Onur Alp Sabuncu (230201045), Tufan Efe Sezgin (230201010).

A configurable genetic algorithm (GA) for N-Queens with an independent solution validator, a random-search
baseline, per-generation CSV logging, and a reproducible batch-experiment mode. Everything is written in C11.

## Requirements
* A C11 compiler (`cc`/`gcc`/`clang`) and `make`. POSIX (`clock_gettime`) – tested on macOS (Apple clang 21).
* Math library (`-lm`) – part of the standard toolchain.
* Optional, **only** for the charts: Python 3 with `matplotlib` (`pip install matplotlib`). The program itself needs nothing else.

## Build
```bash
make            # builds build/nqueens
make test       # builds and runs the 45 correctness tests (prints a Markdown table)
make test-asan  # same tests with AddressSanitizer + UBSan
make strict     # compile with -Werror to prove the code is warning-free
make clean
```

## Run
Interactive menu (no arguments):
```bash
./build/nqueens
```
Menu: 1 configure, 2 show configuration, 3 run GA, 4 run random-search baseline, 5 validate a chromosome,
6 export the last run's generation log to CSV, 7 run a batch experiment, 0 exit. Invalid input is rejected with a
message and asked again; blank input keeps the shown default.

Command line:
```bash
./build/nqueens run --n 8 --seed 1                         # GA with default settings
./build/nqueens run --n 32 --pop 100 --evals 1000000 --sel rank --mut inversion --pm 0.3 \
                    --elite 2 --seed 7 --log results/my_run.csv
./build/nqueens random --n 16 --evals 200000 --seed 3      # random-search baseline
./build/nqueens validate 1 3 0 2                           # independent validator (board[column]=row)
./build/nqueens batch experiments/quick_demo.cfg           # ~1 s demo experiment
./build/nqueens batch experiments/main.cfg                 # full experiment of the report (~1 min)
./build/nqueens batch experiments/main.cfg --output results/my_raw.csv
```
Options of `run`/`random`: `--n --pop --gens --evals --sel tournament|rank --k --pc --mut swap|inversion --pm --elite --seed --log`.
Exit codes: 0 ok (also for an *unsuccessful search*, which is a valid outcome), 1 usage error, 2 invalid configuration, 3 `validate` says "not a solution".

## Example session
```
$ ./build/nqueens run --n 8 --seed 1
=== GA run: N=8, seed=1 ===
Outcome: SOLUTION FOUND (checked by the independent validator)
Termination reason: solution_found
Best conflict count: 0
Fitness evaluations: 268
...
$ ./build/nqueens run --n 3
Outcome: no_solution_exists - the N-Queens problem has no solution for N = 2 or N = 3 ...
$ ./build/nqueens run --n 32 --evals 300
Outcome: UNSUCCESSFUL SEARCH under the specified limits. This does not prove that no solution exists.
```

## Batch experiment file format
Text file, `key = value`, `#` comments (see `experiments/main.cfg`):
```
sizes = 4,8,16,32                  # board sizes (N=2,3 are rejected: no solution exists)
budget = 4:2000, 8:20000, ...      # fitness-evaluation budget per size, shared by all methods
repetitions = 30                   # independent runs per (method, size)
base_seed = 1000                   # seed rule: seed_i = base_seed + i
seeds = 11,22,33                   # optional explicit seed list (overrides rule and repetitions)
population = 100  tournament_size = 3  crossover = 0.9  elite = 2  max_generations = ...   (one per line)
random_baseline = yes
config A = tournament swap 0.10    # name = selection mutation mutation_probability
output = results/main_raw.csv      # summary goes to results/main_raw_summary.csv
```
Output: one row per run (algorithm, N, seed, budget, all GA settings, found, termination reason, best conflicts,
generations, evaluations, best chromosome, time) and a summary per (method, N): success rate, mean/SD/median/IQR of
evaluations **over successful runs only**, mean time, mean final best conflicts of unsuccessful runs.
Re-running with the same file reproduces every column except `time_sec`.

## Project layout
| Path | Content |
|---|---|
| `src/types.h` | structs: `GAConfig`, `Individual`, `Population`, `GenerationStat`, `RunResult` |
| `src/rng.c` | xoshiro256** PRNG (same sequence on every platform) |
| `src/individual.c` | chromosome storage, deep copy, Fisher–Yates shuffle, conflict count |
| `src/validator.c` | **independent** solution validator (diagonal-occupancy method, not the pair count) |
| `src/config.c` | defaults, validation, name tables, N-solvability |
| `src/selection.c` | tournament and linear-rank selection |
| `src/crossover.c`, `src/mutation.c` | order crossover (worked example in header); swap / inversion |
| `src/ga.c` | GA loop (elitism, replacement, termination, logging) and random-search baseline |
| `src/result.c`, `src/logger.c` | budgeted evaluation, result printing, CSV log |
| `src/experiment.c`, `src/stats.c` | batch mode, summary statistics |
| `src/ui.c`, `src/main.c` | menu and command line |
| `tests/` | `test_main.c`, `data/` (valid and invalid experiment files) |
| `experiments/` | `main.cfg`, `pilot.cfg`, `quick_demo.cfg` |
| `results/` | raw results, summaries, convergence logs (kept unmodified) |
| `scripts/` | `verify_results.py` (independent re-validation), `plot_results.py`, `make_convergence_logs.sh` |
| `docs/` | report, plan, test results, contribution table + AI statement, extra technical report PDF, requirements, plan and study guide |

## Reproducing the report
```bash
make && make test
./build/nqueens batch experiments/main.cfg            # results/main_raw.csv, main_raw_summary.csv
sh scripts/make_convergence_logs.sh                   # results/convergence/*.csv
python3 scripts/verify_results.py results/main_raw.csv
python3 scripts/plot_results.py                       # docs/figures/*.png, Fisher/Wilson tables
```

## Design decisions in one place
* **Representation:** `board[column] = row`, always a permutation. Initialisation = Fisher–Yates shuffle.
* **Supported N:** 1..200. N=1 trivial; N=2, 3 answered "no solution exists" without searching; N<=0 invalid.
* **Fitness:** diagonal-conflict pairs with i<j (lower is better). Each offspring costs one evaluation; elites keep cached fitness.
* **Generation index:** 0 = initial population; the reported "generations" is the index of the generation in which the search ended.
* **Progress log:** one CSV row per generation reached, never padded after the run stops. When a run stops inside a
  generation (solution or budget), the last row covers only the members produced so far (elites + evaluated offspring).
* **Mutation probability** is per offspring; **crossover probability** is per mating pair.
* **Rank selection:** member at rank r (0 = best) gets weight (size - r); probability = weight / (size(size+1)/2).
* **Random baseline** uses `seed XOR constant` so it is independent from the GA's initial population.
* **Reproducibility:** own PRNG, no time-based seeding anywhere in the algorithm.
