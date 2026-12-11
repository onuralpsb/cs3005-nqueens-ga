# Test document

* **Inputs, expected results, actual results and pass/fail** of all 45 tests are in
  [`test_results.md`](test_results.md). That file is the verbatim output of `make test`
  (`./build/run_tests`); regenerate it with
  `(./build/run_tests) > docs/test_results.md`.
* Test categories: **normal** (TC01, TC03, TC06–TC09, TC11, TC15–TC17, TC19–TC21, TC23–TC25, TC27, TC31–TC32, TC34, TC36, TC38–TC39),
  **boundary** (TC10, TC13, TC14 probability 0 and 1; TC21 N=1; TC28 budget < population; TC33 N=200; TC23 odd population),
  **invalid input** (TC02, TC04, TC05, TC18, TC19, TC20, TC22, TC35, TC37, TC40–TC45).
* Randomised operators are checked over thousands of generated cases (TC06: 16,000 shuffles; TC09: 54,000 crossovers;
  TC12: 39,000 mutations; TC10, TC13, TC14: 1,000–2,000 trials each), not a single child.
* Additional verification beyond the unit tests (all passed):
  * `make test-asan` – same suite under AddressSanitizer + UndefinedBehaviorSanitizer: no findings.
  * `leaks --atExit -- ./build/run_tests` and for a CLI run: 0 leaks.
  * `make strict` – compiled with `-Wall -Wextra -Wpedantic -Wshadow -Werror`: no warnings.
  * `python3 scripts/verify_results.py results/main_raw.csv` – a Python re-implementation re-validated all 600 raw rows
    (470 claimed solutions): 0 problems.
* Hand-calculated expected values: TC02/TC03 (conflict counts), TC08 (OX example from `src/crossover.h`),
  TC11 (swap/inversion), TC16 (rank probabilities), TC23 (22 evaluations), TC36 (statistics).
