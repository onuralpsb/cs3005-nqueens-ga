#!/usr/bin/env python3
"""Charts and a supplementary confidence-interval table for the report.

Plotting/interval calculation is done outside C (allowed by the assignment);
all headline statistics in results/main_raw_summary.csv are produced by the C program.
Requires: python3, matplotlib.   Usage (from project root):  python3 scripts/plot_results.py
"""
import csv, glob, math, os, statistics
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

RAW = "results/main_raw.csv"
OUT = "docs/figures"
os.makedirs(OUT, exist_ok=True)
METHODS = ["A", "B", "C", "D", "RANDOM"]
COLORS = {"A": "#1f77b4", "B": "#ff7f0e", "C": "#2ca02c", "D": "#d62728", "RANDOM": "#7f7f7f"}

def wilson(k, n, z=1.96):
    if n == 0: return (0, 0)
    p = k / n
    d = 1 + z * z / n
    c = (p + z * z / (2 * n)) / d
    h = z * math.sqrt(p * (1 - p) / n + z * z / (4 * n * n)) / d
    return (max(0, c - h), min(1, c + h))

rows = list(csv.DictReader(open(RAW)))
sizes = sorted({int(r["n"]) for r in rows})

# ---- 1. success rate with Wilson 95% intervals -------------------------
fig, axes = plt.subplots(1, len(sizes), figsize=(13, 3.6), sharey=True)
table = ["| N | Method | Successes / runs | Success rate | Wilson 95 % interval |", "|---|---|---|---|---|"]
for ax, n in zip(axes, sizes):
    for i, m in enumerate(METHODS):
        sel = [r for r in rows if int(r["n"]) == n and r["algorithm"] == m]
        k, tot = sum(int(r["found"]) for r in sel), len(sel)
        lo, hi = wilson(k, tot)
        ax.bar(i, k / tot, color=COLORS[m], yerr=[[k / tot - lo], [hi - k / tot]], capsize=3)
        table.append(f"| {n} | {m} | {k}/{tot} | {k/tot:.2f} | [{lo:.2f}, {hi:.2f}] |")
    ax.set_xticks(range(len(METHODS))); ax.set_xticklabels(METHODS)
    ax.set_title(f"N = {n}"); ax.set_ylim(0, 1.05)
axes[0].set_ylabel("success rate (30 runs each)")
fig.suptitle("Success rate within the evaluation budget (error bars: Wilson 95 % interval)")
fig.tight_layout(); fig.savefig(f"{OUT}/fig_success_rate.png", dpi=150); plt.close(fig)
open("results/main_wilson_intervals.md", "w").write("\n".join(table) + "\n")

# ---- 2. evaluations to first solution (successful runs only) -----------
fig, axes = plt.subplots(1, 2, figsize=(11, 4))
for ax, n in zip(axes, [16, 32]):
    data, labels = [], []
    for m in METHODS:
        v = [int(r["evaluations"]) for r in rows if int(r["n"]) == n and r["algorithm"] == m and r["found"] == "1"]
        if v:
            data.append(v); labels.append(f"{m}\n(n={len(v)})")
        else:
            data.append([]); labels.append(f"{m}\n(n=0)")
    nonempty = [(d, l) for d, l in zip(data, labels) if d]
    ax.boxplot([d for d, _ in nonempty], tick_labels=[l for _, l in nonempty])
    ax.set_yscale("log"); ax.set_ylabel("evaluations to first solution")
    ax.set_title(f"N = {n} (successful runs only)")
fig.tight_layout(); fig.savefig(f"{OUT}/fig_evals_boxplot.png", dpi=150); plt.close(fig)

# ---- 3. convergence ----------------------------------------------------
def load(path):
    xs, ys = [], []
    for r in csv.DictReader(open(path)):
        xs.append(int(r["cumulative_evaluations"])); ys.append(int(r["best_conflicts"]))
    return xs, ys

for n in (16, 32):
    fig, axes = plt.subplots(1, 4, figsize=(15, 3.8), sharey=True)
    for ax, cfg in zip(axes, "ABCD"):
        runs = [load(p) for p in sorted(glob.glob(f"results/convergence/N{n}_{cfg}_seed*.csv"))]
        for xs, ys in runs:
            ax.step(xs, ys, where="post", color=COLORS[cfg], alpha=0.35, lw=0.8)
            ax.plot(xs[-1], ys[-1], "o" if ys[-1] == 0 else "x", color="k", ms=4)  # run ends here
        # median over the runs still active at each checkpoint (ended runs are NOT counted as zero)
        maxx = max(xs[-1] for xs, _ in runs)
        pts = sorted({int(round(10 ** (math.log10(100) + t * (math.log10(maxx) - math.log10(100)) / 150))) for t in range(151)})
        mx, my, active = [], [], []
        for p in pts:
            vals = []
            for xs, ys in runs:
                if xs[-1] >= p:
                    idx = max(i for i, x in enumerate(xs) if x <= p) if xs[0] <= p else None
                    if idx is not None: vals.append(ys[idx])
            if len(vals) >= 3:
                mx.append(p); my.append(statistics.median(vals)); active.append(len(vals))
        ax.plot(mx, my, color="k", lw=2, label="median of still-running runs (>=3)")
        ax.set_xscale("log"); ax.set_title(f"Config {cfg}  (runs: {len(runs)}, solved: {sum(1 for _, y in runs if y[-1] == 0)})")
        ax.set_xlabel("cumulative fitness evaluations")
    axes[0].set_ylabel("best conflicts so far"); axes[0].legend(fontsize=7, loc="upper right")
    fig.suptitle(f"Convergence, N = {n}, seeds 1000-1009. 'o' = solution found, 'x' = budget exhausted; curves end when a run ends")
    fig.tight_layout(); fig.savefig(f"{OUT}/fig_convergence_N{n}.png", dpi=150); plt.close(fig)
print("figures written to", OUT)

# ---- 4. Fisher exact tests on success counts (supplementary) -----------
def fisher_two_sided(k1, n1, k2, n2):
    """Two-sided Fisher exact p for success counts k1/n1 vs k2/n2."""
    K, N = k1 + k2, n1 + n2
    def pmf(x): return math.comb(n1, x) * math.comb(n2, K - x) / math.comb(N, K)
    p_obs = pmf(k1)
    lo, hi = max(0, K - n2), min(n1, K)
    return min(1.0, sum(pmf(x) for x in range(lo, hi + 1) if pmf(x) <= p_obs * (1 + 1e-9)))

def counts(n, m):
    sel = [r for r in rows if int(r["n"]) == n and r["algorithm"] == m]
    return sum(int(r["found"]) for r in sel), len(sel)

pairs = [("A", "B", "selection: tournament vs rank"), ("A", "C", "mutation 0.10 vs 0.02"),
         ("A", "D", "mutation 0.10 vs 0.30"), ("C", "D", "mutation 0.02 vs 0.30"),
         ("A", "RANDOM", "GA baseline vs random"), ("D", "RANDOM", "GA best vs random")]
lines = ["| N | Comparison | Success counts | Fisher exact two-sided p |", "|---|---|---|---|"]
for n in (16, 32):
    for a, b, label in pairs:
        ka, na = counts(n, a); kb, nb = counts(n, b)
        lines.append(f"| {n} | {a} vs {b} ({label}) | {ka}/{na} vs {kb}/{nb} | {fisher_two_sided(ka, na, kb, nb):.4f} |")
open("results/main_fisher_tests.md", "w").write("\n".join(lines) + "\n")
print("\n".join(lines))
