# Steps Followed (Plan) and Status

| Step | Output | Status |
|---|---|---|
| 1. Extracting the requirements, choosing the project | `docs/01_requirements.md` | ✅ |
| 2. Design: module separation, data structures, test plan | `src/types.h`, module list below | ✅ |
| 3. Infrastructure: RNG (xoshiro256**, platform-independent reproducibility), number parsing | `rng.c`, `util.c` | ✅ |
| 4. Representation, initialisation (Fisher–Yates), fitness, **independent validator** | `individual.c`, `validator.c` | ✅ |
| 5. Configuration and its validation | `config.c` | ✅ |
| 6. Selection (tournament, linear rank) | `selection.c` | ✅ |
| 7. OX crossover, swap + inversion mutation | `crossover.c`, `mutation.c` | ✅ |
| 8. GA loop: elitism, odd population size, budget/generation termination, logging | `ga.c`, `result.c`, `logger.c` | ✅ |
| 9. Random-search baseline | `ga.c` (`random_search_run`) | ✅ |
| 10. Batch experiment mode + summary statistics (in C) | `experiment.c`, `stats.c` | ✅ |
| 11. Console menu and command line | `ui.c`, `main.c` | ✅ |
| 12. Correctness tests (45) + ASan + `leaks` + `-Werror` | `tests/test_main.c`, `docs/test_results.md` | ✅ |
| 13. Experiment plan (hypotheses frozen) → pilot → main experiment (600 runs) | `docs/experiment_plan.md`, `results/` | ✅ |
| 14. Independent verification of results, plots, Fisher/Wilson | `scripts/*.py`, `docs/figures/` | ✅ |
| 15. Report, README, contribution table, AI statement, demo script | `docs/report.md`, `README.md` … | ✅ |
| 16. **For you to do:** read and understand the code, correct the contribution table to match reality, confirm the AI statement, **demo video**, git commits | `docs/03_study_guide.md` | ⏳ |
