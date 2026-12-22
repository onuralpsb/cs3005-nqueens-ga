# Study Guide (both of you must know this — individual oral/live task, 20 points)

In the demo you may be asked to “explain this function”, “trace this execution”, “find this bug” or “change this”. Suggested reading order:

1. `src/types.h` — the four main structures. Question: *Why is an `Individual` copied with `memcpy(dst->genes, …)` rather than by struct assignment?* (Struct assignment copies the pointer → two individuals share the same memory.)
2. `src/individual.c` — `individual_shuffle` (Fisher–Yates: start from the last element and pick from `[0,i]` with equal probability), `count_conflicts` (pairs i<j; `|Δrow| == Δcolumn`).
3. `src/validator.c` — Why a different method from fitness? (So that the same bug cannot hide in both places.) The indices `row+col` and `row−col+N−1` identify the same diagonal.
4. `src/selection.c` — Tournament: k random candidates, the one with the fewest conflicts wins. Rank: weight = `size − rank`, probability = weight / `size(size+1)/2`. *Why is roulette on raw conflicts wrong?* (An individual with more conflicts gets a bigger slice.)
5. `src/crossover.c` — Work through OX on paper with the example in `crossover.h` (TC08). Why is the child always a permutation? (`used[]` prevents duplicates, and the empty positions are filled in order.)
6. `src/mutation.c` — Swap: two different positions (`j = rng_int(n-1); if (j>=i) j++`). Inversion: reverse the range `[i..j]`. The probability is *per offspring*.
7. `src/ga.c` — Double buffer (`cur`/`nxt`), elitism (`order[e]`), odd population size (the second child is discarded), budget (`result_evaluate` → `EVAL_BUDGET`), stopping priority: solution > generation limit > budget. `generations` = index of the final generation (0 = initial population).
8. `src/result.c` — `result_evaluate`: budget check, tracking the best, calling the validator at zero conflicts; `result_finalize`: final validation.
9. `src/experiment.c` — Seed rule `base_seed + i`; summary statistics are calculated only from the evaluation counts of **successful** runs; files go `.tmp` → `rename`.
10. `tests/test_main.c` — Every test is tied to a requirement; you should be able to break one (e.g. delete the `used[]` line in OX) and show that it fails.

## Questions likely to be asked
* Why our own RNG instead of `rand()`? → Platform-independent; same seed ⇒ same search.
* Why is random search seeded with `seed ^ constant`? → Otherwise the first 100 individuals of the GA would be the same as the first 100 samples of random search (we saw this in the pilot).
* Why do A–D give the same result at N=4? → The solution is found in the initial population; selection/crossover/mutation never run.
* Why is the “average of successful runs” misleading on its own? → Survivorship bias: C solves only the lucky runs; its average looks low, but its success rate is 9/30.
* Does a failed run prove that there is no solution? → No; it only means that none was found under the stated limits.
* Were the hypotheses supported? → H3 (mutation): yes for success rate; H2 (selection): partly/unclear; the first part of H1 (random ≥ GA at N=8) was not supported.
* Examples of small change tasks: set the tournament size to 5; add a second crossover instead of OX; change the mutation probability from the menu; add an extra column to the log.

## What you need to do (remaining work)
1. Read the code and run `make test` and `./build/nqueens batch experiments/quick_demo.cfg`.
2. Correct the contribution table in `docs/contributions_and_ai_statement.md` to match your **actual division of work**; make the git commits by section (each under its author's own name).
3. `docs/report.md` → `docs/report.html` (see `scripts/build_report_html.py`) → print to PDF from the browser; check the page count (target 10–15).
4. Record the 15–20 minute video (see the example commands in the README).
