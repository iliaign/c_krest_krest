import sys

import matplotlib.pyplot as plt
import pandas as pd

path = sys.argv[1] if len(sys.argv) > 1 else "results.csv"
df = pd.read_csv(path)
mixed = df[df.phase == "mixed"].copy()
build = df[df.phase == "build"].copy()

# --- 1. Cross-check without a reference: checksums must match -----------------
full = mixed[mixed.completed_ops == mixed.ops]
keys = ["distribution", "n", "insert_ratio"]
per_rep = full.groupby(keys + ["rep"]).checksum.nunique()
bad = per_rep[per_rep > 1]
if bad.empty:
    print("Checksums: OK (all structures agree on every completed run)")
else:
    print("Checksums: MISMATCH in")
    print(bad)
    for idx in bad.index:
        sub = full[(full[keys + ["rep"]] == pd.Series(idx, index=keys + ["rep"])).all(axis=1)]
        print(sub[["structure", "checksum"]].to_string(index=False))

# --- 2. Aggregate repetitions -------------------------------------------------
agg = (
    mixed.groupby(["structure", "distribution", "n", "insert_ratio"])
    .agg(
        throughput=("throughput_ops_s", "mean"),
        std=("throughput_ops_s", "std"),
        truncated=("completed_ops", lambda s: False),
    )
    .reset_index()
)
trunc = mixed.assign(is_trunc=mixed.completed_ops < mixed.ops)
agg["truncated"] = (
    trunc.groupby(["structure", "distribution", "n", "insert_ratio"]).is_trunc.any().values
)

dists = sorted(agg.distribution.unique())
ratios = sorted(agg.insert_ratio.unique())
structs = sorted(agg.structure.unique())
colors = {s: f"C{i}" for i, s in enumerate(structs)}

# --- 3. Throughput: rows = distribution, columns = insert ratio ---------------
fig, axes = plt.subplots(
    len(dists), len(ratios), figsize=(4.5 * len(ratios), 3.5 * len(dists)),
    sharex=True, sharey=True, squeeze=False,
)
for i, d in enumerate(dists):
    for j, r in enumerate(ratios):
        ax = axes[i][j]
        for s in structs:
            sub = agg[(agg.structure == s) & (agg.distribution == d) & (agg.insert_ratio == r)]
            sub = sub.sort_values("n")
            ax.errorbar(sub.n, sub.throughput, yerr=sub["std"], marker="o", label=s,
                        color=colors[s], capsize=2)
            cut = sub[sub.truncated]
            ax.scatter(cut.n, cut.throughput, marker="x", s=80, color="black", zorder=5)
        ax.set_xscale("log")
        ax.set_yscale("log")
        ax.set_title(f"{d}, insert={r:.0%}")
        ax.grid(True, which="both", alpha=0.3)
        if j == 0:
            ax.set_ylabel("throughput, ops/s")
        if i == len(dists) - 1:
            ax.set_xlabel("n")
axes[0][0].legend()
fig.suptitle("Mixed workload throughput (x = stopped by time budget)")
fig.tight_layout()
fig.savefig("throughput.png", dpi=150)

# --- 4. Build phase -----------------------------------------------------------
b = build.groupby(["structure", "distribution", "n"]).throughput_ops_s.mean().reset_index()
fig, axes = plt.subplots(1, len(dists), figsize=(4.5 * len(dists), 3.5), sharey=True, squeeze=False)
for j, d in enumerate(dists):
    ax = axes[0][j]
    for s in structs:
        sub = b[(b.structure == s) & (b.distribution == d)].sort_values("n")
        ax.plot(sub.n, sub.throughput_ops_s, marker="o", label=s, color=colors[s])
    ax.set_xscale("log")
    ax.set_yscale("log")
    ax.set_title(f"build, {d}")
    ax.set_xlabel("n")
    ax.grid(True, which="both", alpha=0.3)
axes[0][0].set_ylabel("inserts/s")
axes[0][0].legend()
fig.tight_layout()
fig.savefig("build.png", dpi=150)

# --- 5. Table for the largest n ----------------------------------------------
n_max = agg.n.max()
table = agg[agg.n == n_max].pivot_table(
    index=["distribution", "insert_ratio"], columns="structure", values="throughput"
)
print(f"\nThroughput, ops/s, n = {n_max}")
print(table.round(0).to_string())