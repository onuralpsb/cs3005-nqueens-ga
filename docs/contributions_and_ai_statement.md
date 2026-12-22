# Contribution table and AI-use statement

**Students:** Student A = Onur Alp Sabuncu (230201045), Student B = Tufan Efe Sezgin (230201010)

> **Status: DRAFT TO BE CONFIRMED BY THE STUDENTS.** The "main contributor" and "reviewer" columns follow the assignment's suggested division of
> work and must be changed to match who really wrote / reviewed each part and which commits show it. The assessment explicitly requires
> that *both* students contributed to implementation, testing and documentation, and both will be questioned individually.

## Contribution table
| Task or module | Main contributor | Reviewer | Evidence |
|---|---|---|---|
| Representation, initialisation (Fisher–Yates), fitness | Student A | Student B | `src/individual.c`, `src/rng.c`, TC03, TC06–TC07 |
| Independent solution validator | Student A | Student B | `src/validator.c`, TC01–TC05, TC31, `scripts/verify_results.py` |
| Configuration and input validation | Student A | Student B | `src/config.c`, `src/util.c`, TC17–TC22, TC37 |
| Parent selection (tournament, rank) | Student A | Student B | `src/selection.c`, TC15–TC16 |
| Order crossover | Student B | Student A | `src/crossover.c`, TC08–TC10 |
| Swap / inversion mutation | Student B | Student A | `src/mutation.c`, TC11–TC14 |
| Replacement, elitism, termination | Student B | Student A | `src/ga.c`, TC23–TC24, TC27–TC28 |
| Progress logging and CSV export | Student B | Student A | `src/logger.c`, TC34–TC35 |
| Batch experiment mode, summary statistics | Student B | Student A | `src/experiment.c`, `src/stats.c`, TC36, TC38–TC45 |
| GA integration, random-search baseline | Both | Both | `src/ga.c`, TC25–TC32 |
| Console UI / command line | Both | Both | `src/ui.c`, `src/main.c`, `README.md` |
| Test suite and test document | Both | Both | `tests/test_main.c`, `docs/test_results.md` |
| Experimental evaluation (plan, runs, analysis) | Both | Both | `docs/experiment_plan.md`, `experiments/`, `results/`, `docs/report.md` |
| Report and demonstration video | Both | Both | `docs/report.md`, recorded video |

Version control: a `git` repository exists in the project folder. Commit history should show both students' work; no commits have been made yet.

## AI-use statement
**Tool:** Claude Code (Anthropic; model Claude Sonnet 5.5), used in an agentic session with shell access.

**Main purposes:** reading and summarising the assignment PDF; choosing the project; designing the module structure; generating the C implementation,
unit tests, experiment configurations, plotting/verification scripts, and the first drafts of the README, report and test document.

**How the outputs were verified or corrected (all done by running the code):**
1. Compiled with `-Wall -Wextra -Wpedantic -Wshadow`, and with `-Werror` (`make strict`): no warnings.
2. Wrote 45 tests with hand-calculated expectations (conflict counts of small boards, the OX worked example, swap/inversion examples, the 22-evaluation count of an odd
   population, rank probabilities, statistics) and ran them: all pass.
3. Ran the suite under AddressSanitizer + UndefinedBehaviorSanitizer and `leaks`: this exposed one defect in the *test* (comparing padded structs
   with `memcmp`), which was corrected; no leaks.
4. Re-validated all 600 raw experiment rows (470 claimed solutions) with an independent Python implementation (`scripts/verify_results.py`).
5. A pilot experiment exposed a design flaw (random baseline and GA used the same random numbers for the first 100 chromosomes); it was corrected and
   the pilot output kept. The result tables in the report are copied from `results/main_raw_summary.csv`, which was produced by the program.
6. Hypotheses were written down before the main run (`docs/experiment_plan.md`); the report states where the data did not support them.

7. An extra experiment comparing swap and inversion mutation (`experiments/inversion_compare.cfg`, results in `results/inversion_compare*.csv`) was configured and run by Claude in a separate session; its configuration A reproduced configuration A of the main run exactly. The students must re-run it themselves before citing it.
8. A second, shorter technical report (`docs/NQueens_Technical_Report.pdf`) was laid out by Claude in a separate session from the existing report, results and test files.

**What the students must still do:** read and understand every module (see `docs/03_calisma_rehberi_TR.md`), re-run the commands in the README,
correct this statement and the contribution table to describe their own actual work, and record the demonstration. No references/citations were included in the report, so none had to be verified.
