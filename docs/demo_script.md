# Demonstration script (target 15–20 min; both students speak)

| Min | Who | What to show |
|---|---|---|
| 0–1 | A | Project goal, the three-part structure (algorithm, validator, experiments). |
| 1–3 | A | `src/types.h` and the module list; `board[column]=row`; why permutations remove row/column conflicts. Show `individual_shuffle` (Fisher–Yates) and `count_conflicts`. |
| 3–5 | A | `validator.c`: why it uses diagonal tables instead of the fitness code. Terminal: `./build/nqueens validate 1 3 0 2` (valid), `validate 0 1 2 3` (conflict), `validate 0 0 1 2` (duplicate). |
| 5–8 | B | `crossover.h` worked example on the board; run test TC08. `mutation.c`: swap vs. inversion, per-offspring probability. `selection.c`: tournament and rank formula (TC15, TC16). |
| 8–10 | B | `ga.c`: generation loop, double-buffered populations, elitism, odd population, budget check in `result_evaluate`. |
| 10–12 | Both | Menu demo: option 1 configure, 3 run N=8 (solution + board), N=3 ("no solution"), N=32 with `--evals 300` ("unsuccessful search … does not prove"), option 6 export CSV and open it. Show an invalid input being rejected. |
| 12–14 | Both | `make test` (45 PASS), `make test-asan`, `make strict`; mention `leaks`. Show `scripts/verify_results.py` output. |
| 14–17 | Both | Experiment: `docs/experiment_plan.md` (question, hypotheses, variables), run `batch experiments/quick_demo.cfg`, explain seed rule and same-seed reproducibility (TC39). Show `results/main_raw_summary.csv` and Figures 1, 3, 4. |
| 17–19 | Both | Conclusions: GA vs. random, mutation, selection (partly supported), survivorship caveat for means over successful runs, limitations. |
| 19–20 | Both | Contribution table, AI-use statement, how each of us verified AI output. |

Be ready for live tasks: explain a function, trace OX on a small example, change a default (e.g. tournament size), explain why `memcmp` on structs was wrong.
