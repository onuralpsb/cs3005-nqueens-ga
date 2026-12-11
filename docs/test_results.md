| ID | Test | Expected | Actual | Result |
|---|---|---|---|---|
| TC01 | Known valid chromosome [1,3,0,2], N=4 | validator OK, conflicts 0 | validator=0 conflicts=0 | PASS |
| TC02 | Main diagonal [0,1,2,3] (all 6 pairs conflict) | 6 conflicts; validator rejects (diagonal) | conflicts=6 code=4 | PASS |
| TC03 | Hand-counted [0,2,1,3]: pairs (0,3) and (1,2) conflict | 2 conflicts | conflicts=2 | PASS |
| TC04 | Duplicate row value [0,0,1,2] | VAL_DUPLICATE | code=3 (row 0 is used more than once (column 1)) | PASS |
| TC05 | Out-of-range rows [0,1,2,4] and [0,-1,2,3]; also N=0 and N=201 | VAL_OUT_OF_RANGE x2, VAL_BAD_SIZE x2 | 2 2 1 1 | PASS |
| TC06 | Initialisation always yields permutations (2000 shuffles x 8 sizes incl. N=1 and N=200) | 0 invalid | 0 invalid of 16000 | PASS |
| TC07 | Deep copy: changing the copy does not change the original | distinct buffers, original intact | same_ptr=0 orig[0]=5 (was 5) | PASS |
| TC08 | OX worked example (cuts 2..4), hand-computed in crossover.h | child1=[4 1 0 2 7 3 5 6], child2=[2 7 4 0 1 6 3 5] | child1=[4 1 0 2 7 3 5 6] | PASS |
| TC09 | Crossover (p=1) always yields permutations without missing/duplicate rows (random parents, many N) | 0 invalid children | 0 invalid of 54000 crossovers | PASS |
| TC10 | Crossover probability 0: children equal parents, own memory, parent unaffected by child edits | 0 violations in 1000 trials | 0 violations | PASS |
| TC11 | Mutation hand examples on [0..5]: swap(1,4), inversion(1..4) | [0 4 2 3 1 5] and [0 4 3 2 1 5] | swap=[0 4 2 3 1 5] | PASS |
| TC12 | Swap and inversion mutation (p=1) preserve permutation validity (many random cases) | 0 invalid | 0 invalid | PASS |
| TC13 | Mutation probability 0 never changes a chromosome | 0 violations in 2000 trials | 0 violations | PASS |
| TC14 | Mutation probability 1 always mutates (changes) the chromosome | 0 violations in 2000 trials | 0 violations | PASS |
| TC15 | Tournament (k=3) favours fewer conflicts but still picks the worst sometimes (10 members, 100000 picks) | count[best] > count[worst] > 0 (theory: 27.1% vs 0.1%) | best=26946 worst=115 | PASS |
| TC16 | Rank selection: P(rank r)=(N-r)/55; probabilities sum to 1; best ~18.2%, worst ~1.8% (110000 picks) | sum=1, best~20000, worst~2000 | sum=1.000000 best=19972 worst=2066 | PASS |
| TC17 | Default configuration is valid | accepted | accepted | PASS |
| TC18 | Invalid parameters are rejected (N=0,-5,201; pop=1; gens<0; evals=0; k=0; k>pop; pc,pm out of range or NaN; elite<0; elite>=pop) | all 14 rejected | 14 of 14 rejected | PASS |
| TC19 | N=2 has no solution: clear response, nothing searched | found=0, reason=no_solution_exists, 0 evals | found=0 reason=no_solution_exists evals=0 | PASS |
| TC20 | N=3 (random baseline) has no solution: same clear response | found=0, reason=no_solution_exists | found=0 reason=no_solution_exists | PASS |
| TC21 | N=1 trivial solution [0] | found, validated, board [0] | found=1 validated=1 board[0]=0 | PASS |
| TC22 | N=0 (non-positive) is invalid input | returns error, reason=invalid_config | rc=-1 reason=invalid_config msg='board size must be positive (got 0)' | PASS |
| TC23 | Odd population (7, elite 2, 3 generations): 7 + 3*(7-2) = 22 evaluations | evals=22, generations=3, reason=max_generations | evals=22 gens=3 reason=max_generations | PASS |
| TC24 | Elitism (elite=2, high mutation): best conflicts per generation never increases | non-increasing over all logged generations | rows=84 monotone=1 | PASS |
| TC25 | Same seed + same configuration reproduces the search (log, evaluations, best chromosome) | identical | evals 1057/1057 rows 11/11 | PASS |
| TC26 | Different seed gives a different search trajectory | logs differ | rows 11 vs 307 | PASS |
| TC27 | GA stops exactly at the evaluation budget (N=32, budget 1234) | evals=1234, reason=max_evaluations | evals=1234 reason=max_evaluations | PASS |
| TC28 | Budget (40) smaller than the population (100): stops during generation 0 | evals=40, generation 0 | evals=40 gen=0 | PASS |
| TC29 | Random search stops exactly at the evaluation budget (N=32, budget 777) | evals=777, reason=max_evaluations | evals=777 reason=max_evaluations | PASS |
| TC30 | Unsuccessful run is labelled as an unsuccessful search, not as proof of no solution | found=0; text contains 'UNSUCCESSFUL SEARCH' and 'does not prove' | found=0 label_present=1 | PASS |
| TC31 | Every claimed solution (40 GA runs, N=6 and 8) passes the independent validator | all found runs validated, at least one found | found=40/40 validated_ok=1 | PASS |
| TC32 | Random-search baseline uses the same chromosome + validator and solves N=8 within 1e6 evaluations | found, validated | found=1 evals=237 | PASS |
| TC33 | Largest supported board N=200 runs and respects the budget | evals=2000, no crash | evals=2000 best=65 | PASS |
| TC34 | CSV progress log has the required header and one row per logged generation | header ok; rows = log_count | lines=23 log_count=22 | PASS |
| TC35 | Log writer reports failure for an unwritable path | returns -1 | returns -1 | PASS |
| TC36 | Statistics by hand: median{1,2,3,4}=2.5; mean{2,4,4,4,5,5,7,9}=5; sample SD=2.13809 | 2.5 / 5 / 2.138 | 2.5000 / 5.0000 / 2.1381 | PASS |
| TC37 | Strict number parsing rejects '12abc', '', overflow, out-of-range; accepts ' 42 ' | 4 rejections, 1 acceptance | lv=42 | PASS |
| TC38 | Valid experiment file loads (2 sizes, 2 configs, 3 seeds from rule base_seed+i) | accepted; seeds 7,8,9 | rc=0 err='' | PASS |
| TC39 | Batch mode: 18 run rows + header; repeating it reproduces every column except time | 19 lines, identical | rc=0 lines=19/19 identical=1 | PASS |
| TC40 | Experiment file with a missing budget for one size is rejected | rejected with message | rc=-1 err='no evaluation budget given for N=8' | PASS |
| TC41 | Experiment file listing N=3 (unsolvable) is rejected | rejected with message | rc=-1 err='tests/data/exp_bad_size.cfg line 1: sizes: N=3 has no solution; remove it from the experiment' | PASS |
| TC42 | Experiment config with mutation probability 1.5 is rejected | rejected | rc=-1 err='tests/data/exp_bad_prob.cfg line 3: config A: mutation probability '1.5' not in [0,1]' | PASS |
| TC43 | Missing experiment file is reported, not a crash | rejected with message | rc=-1 err='cannot open experiment file 'tests/data/does_not_exist.cfg'' | PASS |
| TC44 | Experiment file listing the same board size twice (8,8) is rejected | rejected with message | rc=-1 err='tests/data/exp_dup_size.cfg line 1: sizes: N=8 is listed twice' | PASS |
| TC45 | Experiment file defining configuration name A twice is rejected | rejected with message | rc=-1 err='tests/data/exp_bad_name.cfg line 5: config name 'A' is used twice' | PASS |

**Summary: 45 tests, 45 passed, 0 failed.**
