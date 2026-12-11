#!/bin/sh
# Generates per-generation CSV logs for the convergence charts (N=16 and N=32,
# configurations A-D, seeds 1000..1009). Run from the project root after `make`.
set -e
mkdir -p results/convergence
for n in 16 32; do
  if [ "$n" = 16 ]; then budget=200000; else budget=1000000; fi
  for seed in 1000 1001 1002 1003 1004 1005 1006 1007 1008 1009; do
    ./build/nqueens run --n $n --evals $budget --gens 100000000 --sel tournament --mut swap --pm 0.10 --seed $seed --log results/convergence/N${n}_A_seed${seed}.csv > /dev/null
    ./build/nqueens run --n $n --evals $budget --gens 100000000 --sel rank       --mut swap --pm 0.10 --seed $seed --log results/convergence/N${n}_B_seed${seed}.csv > /dev/null
    ./build/nqueens run --n $n --evals $budget --gens 100000000 --sel tournament --mut swap --pm 0.02 --seed $seed --log results/convergence/N${n}_C_seed${seed}.csv > /dev/null
    ./build/nqueens run --n $n --evals $budget --gens 100000000 --sel tournament --mut swap --pm 0.30 --seed $seed --log results/convergence/N${n}_D_seed${seed}.csv > /dev/null
  done
done
echo "logs written to results/convergence"
