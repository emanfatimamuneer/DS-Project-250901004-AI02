import pandas as pd

df = pd.read_csv("../results/results.csv")

def show(n, order):
    d = df[(df.N == n) & (df.order == order)]
    rows = []
    for s, g in d.groupby("structure"):
        g = g.set_index("operation")
        rows.append({
            "Structure": s,
            "Insert (ms)": round(g.loc["insert", "time_ms"], 1),
            "Height": int(g.loc["insert", "height"]),
            "Memory (MB)": round(g.loc["insert", "memory_mb"], 2),
            "Lookup hit (ms/op)": round(g.loc["lookup_hit", "ms_per_op"], 5),
            "Range 1000 (ms/op)": round(g.loc["range_1000", "ms_per_op"], 4),
            "Mixed 10k (ms)": round(g.loc["mixed", "time_ms"], 1),
        })
    print(f"\n=== N = {n}, order = {order} ===")
    print(pd.DataFrame(rows).to_string(index=False))

show(100000, "random")
show(100000, "sorted")
show(50000, "random")   # Sorted Array's random run stops at 50k (or 25k)