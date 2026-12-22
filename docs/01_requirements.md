# CS3005 Term Project — Requirements Explained (Project 3: N-Queens GA)

**Team:** Onur Alp Sabuncu (230201045) · Tufan Efe Sezgin (230201010)
**Chosen project:** Project 3 — *N Queens Genetic Algorithm Solver and Experimental Analysis Platform in C*

## 0. Why Project 3?
Of the three projects, this is the easiest to explain and defend: a single problem (N-Queens), a single data structure
(a permutation array), no complicated file formats or interface, and the correctness of a result can be proven with an
**independent validator**. Project 1 (image processing) requires many algorithms (Canny, LBP, 5 filters …) and PGM parsing;
Project 2 (student registration system) requires many business rules, persistence and data consistency.

## 1. Requirements common to all projects (PDF pages 1–2)

| # | Requirement | How this project meets it |
|---|---|---|
| G1 | Main application in **C**; a console interface is sufficient | `src/*.c`, console menu + command line |
| G2 | **Structs** for the main entities, **pointers + dynamic memory** where appropriate | `Individual`, `Population`, `GAConfig`, `RunResult`; chromosomes allocated with `malloc` |
| G3 | Meaningful `.c/.h` separation; user interaction / core processing / file operations kept apart | `ui.c` ↔ `ga.c`, `selection.c` … ↔ `logger.c`, `experiment.c` |
| G4 | Input validation, error handling without crashing | `util.c` (strict number parsing), `config_validate`, menu asks again on bad input |
| G5 | Results of file operations and memory allocations are checked | every `fopen/malloc/fclose` is checked; CSV is written to `.tmp` first, then `rename`d |
| G6 | Allocated memory is freed before termination | `*_free` functions; `leaks` tool: 0 leaks |
| G7 | Compiler warnings enabled and resolved | `-Wall -Wextra -Wpedantic -Wshadow`; `make strict` (`-Werror`) gives no warnings |
| G8 | The whole application must not be inside `main()`; operations must be testable independently of the menu | `main.c` is 7 lines; `tests/test_main.c` calls the core functions directly |
| G9 | Required algorithms in C; external tools only for data preparation/plots | GA, selection, OX, mutation and statistics are all in C; Python only for plots/additional interval calculations |
| G10 | AI use is allowed, but **verification + understanding** are required; short AI-use statement | `docs/contributions_and_ai_statement.md` |
| G11 | Both students must work on code, tests and documentation; **contribution table**; version control | contribution table + `git` repository |
| G12 | **≥ 15 documented tests** (normal, boundary, invalid input); repeated experiment ≠ correctness test | **45 tests** (`docs/test_results.md`) |
| G13 | Before the experiment: research question, hypothesis, variables, comparison conditions, measurements; raw result files are kept | `docs/experiment_plan.md`, `results/*.csv` |

## 2. Deliverables (PDF page 2, “Common deliverables”)
1. All C source/header files → `src/`, `tests/`
2. README (build, run, dependencies, example command/menu) → `README.md`
3. Example input and test data → `experiments/*.cfg`, `tests/data/`
4. Test document (input, expected, actual, pass/fail) → `docs/test_results.md`
5. Experiment configurations + raw results → `experiments/`, `results/`
6. Technical report, **≈10–15 pages** (excluding appendices and source code) → `docs/report.md` (+ `report.html`)
7. Contribution table + AI-use statement → `docs/contributions_and_ai_statement.md`
8. **15–20 minute demo video** → *the recording is the only part you have to do yourselves*; commands: the example commands in the README

## 3. Requirements specific to Project 3 (PDF pages 12–16)

### 3.1 Problem and chromosome representation
* **N = 4, 8, 16, 32 must be supported**, and other N within the documented range must also be accepted → supported range **1..200**.
* **Permutation representation:** `board[column] = row`. Every chromosome contains the values 0…N−1 **exactly once** →
  exactly one queen in every row/column; only **diagonal conflicts** remain.
* The initial population is produced by **shuffling**; assigning an independent random row to each column is FORBIDDEN
  (because it produces duplicates). → Fisher–Yates.
* Special cases must be explained: **N=1** has the trivial solution `[0]`; **N=2 and N=3** have no solution; **N ≤ 0** is invalid.
  An unsolvable/unsupported case must get a **clear response** (no search is run; “no solution” is reported).

### 3.2 Architecture
* Structures: **individual, population, GA configuration, run result.**
* Configuration fields: board size, population size, maximum generations, maximum number of **fitness evaluations**,
  selection method, crossover probability, mutation probability, elite count, random seed.
* Chromosome memory is dynamic; **copying must be careful**: two individuals must not share the same writable memory (deep copy).
* Initialisation, evaluation, selection, crossover, mutation, replacement, validation, logging and user interaction
  must be **separate modules**.

### 3.3 Conflict calculation and independent validation
* **Diagonal conflict** for columns i < j: `|board[i] − board[j]| = |i − j|`. Every pair is counted **once**.
* **Objective function:** number of conflicts; **lower is better**, 0 = conflict-free.
* **A separate final solution validator:** value range, no duplicates, exactly one queen per column, no diagonal conflicts.
  The validator checks **the chromosome directly, without trusting the stored fitness value**. **Every reported solution** is validated.

### 3.4 Parent selection
* **Tournament** selection (adjustable tournament size) and **rank-based** selection.
* For rank selection, how probabilities are assigned from the ranking must be documented.
* It must be explained how each method favours good individuals while still giving weak ones a chance.
* **Using the raw conflict count as a roulette weight is forbidden** (it favours individuals with more conflicts).

### 3.5 Crossover
* **OX or PMX**; it must preserve a valid permutation. It must be documented with a small **worked example**; adjustable
  probability; parents must be copied correctly when crossover is skipped; children must have no missing/duplicate values;
  modifying a child must not modify a parent. (A second operator is optional.)

### 3.6 Mutation
* **Swap** and **inversion**; both preserve the permutation. The user chooses the operator and the probability.
* The probability is **per offspring** (0.10 → each offspring has a 10% chance of being mutated). How positions/segment ends
  are chosen is documented.

### 3.7 Replacement and elitism
* Generational replacement + adjustable **elitism**: the best *k* individuals are preserved; enough offspring are produced to
  restore the population size; an **odd population size** is handled; parent data is not overwritten while still needed; the
  fitness of new/changed chromosomes is recalculated; memory ownership is correct. The elite count must be ≥ 0 and smaller than the population.

### 3.8 Termination and output
* Stopping conditions: validated solution found / generation limit / fitness evaluation budget.
* Output: whether a solution was found, stopping reason, best chromosome, best conflict count, completed generations,
  number of evaluations, elapsed time, configuration and seed.
* A failed run is labelled an **“unsuccessful search under the stated limits”**; **it must not be presented as proof that the
  problem has no solution.** The board is displayed readably (for large boards a coordinate list is sufficient).

### 3.9 Progress logging
* For every generation: generation number, **best / average / worst** conflicts, **cumulative evaluations**.
* **CSV export**; the convergence plots in the report come from these logs. Missing generations of runs that finished early
  must not silently count as “0 conflicts”; how runs of different lengths are summarised in the plot must be explained.

### 3.10 Random-search baseline
* Generate a random permutation → evaluate → keep the best → repeat until solution/budget. **The same chromosome definition and
  the same validator** are used. Its purpose is to measure whether the GA really provides a benefit.

### 3.11 Batch experiment mode and reproducibility
* A mode that runs several configurations automatically. The user specifies: **list of board sizes, number of repetitions,
  seed list or generation rule, selected GA configurations, evaluation budget, output file name.**
* **Same seed + same configuration ⇒ same search behaviour** (except time). The seed, settings, result and measurements of every run are stored.

### 3.12 Required experimental investigation
* **Question:** How do the selection method and the mutation rate affect the success and the search effort of the N-Queens GA?
* At least 4 configurations: **A** Tournament+Swap+base rate; **B** Rank+Swap+same rate as A; **C** Tournament+Swap+lower
  than A; **D** Tournament+Swap+higher than A. **Everything else is fixed.**
* **N = 4, 8, 16, 32**; **≥ 10 independent seeds** for every configuration × N; a documented budget for every N and **the same
  budget for all methods.** Random search is compared with the same N, repetitions and budget.
* To be reported: **success rate; evaluations to the first solution (successful runs); time; final best conflicts for failed
  runs; a measure of variability (SD or IQR).** An average calculated only from successful runs is **labelled as such and
  presented together with the success rate**.
* To be discussed: did the GA beat random search; what changed as N increased; did changing mutation improve success/speed;
  did the selection comparison support the hypothesis; **the limitations caused by the number of runs/settings.**
* “You do not have to solve every run”: a correct implementation + **honest evaluation** is expected.

### 3.13 Required test examples → which test covers them
| Required test | Test no. |
|---|---|
| Known valid chromosome `[1,3,0,2]` (N=4) | TC01 |
| Known chromosome with diagonal conflicts | TC02, TC03 |
| Duplicate / out-of-range row value | TC04, TC05 |
| Initialisation always produces a permutation | TC06 |
| Crossover always produces a permutation (many samples) | TC08, TC09 |
| Mutation preserves the permutation (many samples) | TC11, TC12 |
| Mutation probability 0 | TC13 (probability 1: TC14) |
| Crossover probability 0 | TC10 |
| Odd population size | TC23 |
| Invalid parameter values | TC18, TC22 (+ TC40–45 experiment file) |
| Correctness of elitism | TC24 |
| Reproducibility with a fixed seed | TC25, TC26, TC39 |
| Termination at the evaluation budget | TC27, TC28, TC29 |
| Correct failure reporting | TC30 |
| Final validation of every claimed solution | TC31 (+ 470 solutions with `scripts/verify_results.py`) |

## 4. Assessment (PDF page 17)
| Component | Points | Type |
|---|---|---|
| Required functionality and correctness | 25 | Group |
| Program design and C implementation | 15 | Group |
| Testing, validation, error handling | 15 | Group |
| Experiment design and analysis | 10 | Group |
| Documentation and reproducibility | 5 | Group |
| **Individual understanding and live task** | **20** | **Individual** |
| Documented contribution and progress | 10 | Individual |

> **Important:** During the demo, *either student* may be asked to explain a function, trace an execution, diagnose an error or
> make a small change. Both of you should therefore study `docs/03_study_guide.md`.

## 5. Suggested schedule (30 days)
Days 1–4 requirements/design/test plan · 5–11 working core · 12–18 full functionality · 19–22 tests + experiment plan ·
23–25 experiments · 26–28 analysis/report/corrections · 29–30 submission + individual demo.
