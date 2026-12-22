import os
import pandas as pd
import matplotlib.pyplot as plt

df = pd.read_csv("results/results.csv")
os.makedirs("results/plots", exist_ok=True)
colors = {"SortedArray": "tab:red", "AVLTree": "tab:blue", "BPlusTree": "tab:green"}

def plot(op, col, order, title, ylabel, fname, logy=True):
    d = df[(df.operation == op) & (df.order == order)]
    plt.figure(figsize=(6, 4))
    for name, g in d.groupby("structure"):
        g = g.sort_values("N")
        plt.plot(g.N, g[col], marker="o", label=name, color=colors[name])
    plt.xlabel("N (records)")
    plt.ylabel(ylabel)
    plt.title(title)
    if logy:
        plt.yscale("log")
    plt.grid(True, alpha=0.3)
    plt.legend()
    plt.tight_layout()
    plt.savefig("results/plots/" + fname, dpi=150)
    plt.close()

for order in ["random", "sorted"]:
    plot("insert", "time_ms", order, f"Insert time ({order} order)", "Time (ms)", f"insert_{order}.png")
    plot("lookup_hit", "ms_per_op", order, f"Lookup hit ({order})", "ms per lookup", f"lookup_{order}.png")
    plot("range_1000", "ms_per_op", order, f"Range query, 1000 records ({order})", "ms per query", f"range1000_{order}.png")
    plot("mixed", "time_ms", order, f"Mixed 10,000 ops ({order})", "Time (ms)", f"mixed_{order}.png")
    plot("insert", "memory_mb", order, f"Memory ({order})", "Memory (MB)", f"memory_{order}.png", logy=False)
    plot("insert", "height", order, f"Structure height ({order})", "Height", f"height_{order}.png")

print("Plots saved in results/plots/")