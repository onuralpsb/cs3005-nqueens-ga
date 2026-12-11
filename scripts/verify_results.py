#!/usr/bin/env python3
"""Independent re-check of results/*_raw.csv (does not use any C code).

For every row it recomputes the conflict count of best_chromosome and checks
that found==1 exactly when the chromosome is a valid N-queens solution, that the
chromosome is a permutation, and that evaluations <= budget.
Usage: python3 scripts/verify_results.py results/main_raw.csv
"""
import csv, sys

def conflicts(b):
    n = len(b)
    return sum(1 for i in range(n) for j in range(i + 1, n) if abs(b[i] - b[j]) == j - i)

def main(path):
    rows = bad = found = 0
    with open(path, newline="") as f:
        for r in csv.DictReader(f):
            rows += 1
            b = [int(x) for x in r["best_chromosome"].split()]
            n = int(r["n"])
            ok = (len(b) == n and sorted(b) == list(range(n)))
            c = conflicts(b) if ok else -1
            claimed = int(r["found"])
            problems = []
            if not ok: problems.append("not a permutation")
            if c != int(r["best_conflicts"]): problems.append(f"conflicts {c} != logged {r['best_conflicts']}")
            if claimed != (1 if c == 0 else 0): problems.append("found flag inconsistent")
            if int(r["evaluations"]) > int(r["budget"]): problems.append("budget exceeded")
            if claimed and r["termination"] != "solution_found": problems.append("termination mismatch")
            if not claimed and r["termination"] != "max_evaluations": problems.append("termination mismatch")
            found += claimed
            if problems:
                bad += 1
                print("PROBLEM", r["algorithm"], r["n"], r["seed"], problems)
    print(f"{path}: {rows} rows checked, {found} claimed solutions re-validated, {bad} problems")
    return 1 if bad else 0

if __name__ == "__main__":
    sys.exit(main(sys.argv[1]))
