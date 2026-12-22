# MiniVCS-Index

**Benchmarking Sorted Array, AVL Tree and B+ Tree for Commit-History Indexing in a Version Control System**

![C++17](https://img.shields.io/badge/C%2B%2B-17-blue)
![Course](https://img.shields.io/badge/Course-209111%20Data%20Structures-informational)
![Release](https://img.shields.io/badge/release-v1.0--final-success)

| | |
|---|---|
| **Student** | Eman Fatima |
| **Reg. No. / Section** | 250901004 / AI02 |
| **Course** | 209111 – Data Structures, Fall 2026 |
| **Institute** | Institute of Space Technology, Department of Computing |
| **Instructor** | Hashim Ayub |

---

## Table of Contents

1. [Problem Statement](#problem-statement)
2. [Data Structures Compared](#data-structures-compared)
3. [Dataset](#dataset)
4. [Operations and Metrics](#operations-and-metrics)
5. [Project Structure](#project-structure)
6. [Build and Run](#build-and-run)
7. [Benchmark Summary](#benchmark-summary)
8. [Key Findings](#key-findings)
9. [Limitations and Future Work](#limitations-and-future-work)
10. [Tools and AI Declaration](#tools-and-ai-declaration)

---

## Problem Statement

Version control systems store very large commit histories and must answer queries such as
*look up a commit*, *list all commits in a time window* and *record or prune commits* quickly.
The index that holds commit metadata largely decides how fast these operations are.

This project implements three commit-metadata indexes **from scratch in C++17** behind one common
interface (`IIndex`) and runs them on **identical data, identical workloads and the same machine**.
The goal is to determine **which structure is best, which is worst, and why**, using complexity
analysis and empirical measurements.

## Data Structures Compared

| Role | Structure | Idea | Strength | Weakness |
|---|---|---|---|---|
| **Baseline** | Sorted Dynamic Array + binary search | Contiguous array that doubles when full | Simple, cache-friendly, fast lookups | O(n) insert/delete (element shifting) |
| **Intermediate** | AVL Tree | Self-balancing BST using LL, RR, LR, RL rotations | Guaranteed O(log n) for every operation | Pointer-heavy, deep (height 17–20 at 100k) |
| **Optimized** | B+ Tree (32 keys per node) | Records only in leaves, leaves linked by `next` pointers | Very shallow (height 4), fastest lookups and range queries | Slower inserts (node shifting and splits), more memory |

All three implement the same interface:

```cpp
insert(const Commit&)      find(key)      remove(key)
range(low, high)           size()         memoryBytes()      height()
```

A `Stats` object inside every index counts **key comparisons** and **node accesses**.

## Dataset

- **100,000 synthetic commit records**, generated with a fixed seed (`data_scripts/generates_commits.py`).
- Schema: `key, timestamp, id, author, branch, parent_id, files_changed`.
  - `key = timestamp × 1000 + counter` (unique 64-bit index key).
- Benchmarked at **N = 10k, 25k, 50k, 100k** in two insertion orders:
  - **sorted** (time-ordered, like real commits)
  - **random**
- The raw CSV is excluded from Git (over 7 MB); regenerate it with the script below.

## Operations and Metrics

| Operations | Metrics |
|---|---|
| Bulk insert of N records | Execution time (ms) and ms per operation |
| Ordered traversal | Tree height |
| 10,000 point lookups (hit and miss) | Memory (MB), computed per structure |
| Range queries (100, 1,000 and 10,000 records) | Key comparisons |
| 10,000-operation mixed workload (40% lookup, 25% insert, 20% range, 15% delete) | Node accesses |
| Delete of 10% of the records | |

Every structure receives the same dataset, seed and operation sequence. Results are written to
`results/results.csv`.

## Project Structure

```text
DS-Project-250901004-AI02/
├── src/
│   ├── commit.h          # Commit record
│   ├── stats.h           # Comparison / node-access counters
│   ├── iindex.h          # Common index interface
│   ├── sorted_array.h    # Baseline: sorted dynamic array
│   ├── avl_tree.h        # Intermediate: AVL tree
│   ├── b_plus_tree.h     # Optimized: B+ tree with linked leaves
│   ├── csv_loader.h      # Dataset loader
│   ├── benchmark.h       # Benchmark harness and CSV export
│   └── main.cpp          # Entry point (verification tests or benchmark)
├── data_scripts/
│   ├── generates_commits.py   # Synthetic dataset generator
│   ├── make_plots.py          # Plots from results.csv
│   └── table_values.py        # Summary tables for the report
├── data/                 # Generated dataset (not tracked)
├── results/
│   ├── results.csv       # Raw benchmark output
│   └── plots/            # Generated figures
├── report/               # Technical report (PDF)
└── README.md
```

## Build and Run

**Requirements:** g++ with C++17 support (tested with MSYS2 UCRT64 on Windows), Python 3 with
`pandas` and `matplotlib` (only for data generation and plots).

```bash
# 1. Generate the dataset (100,000 records)
python data_scripts/generates_commits.py 100000 data/commits_100k.csv

# 2. Compile
g++ -std=c++17 -O2 -Wall -Wextra src/main.cpp -o bin/minivcs.exe

# 3a. Correctness tests (find / range / remove checks on each structure)
./bin/minivcs.exe data/commits_100k.csv

# 3b. Full benchmark (writes results/results.csv; takes several minutes)
./bin/minivcs.exe benchmark data/commits_100k.csv

# 4. Plots and summary tables
pip install pandas matplotlib
python data_scripts/make_plots.py
python data_scripts/table_values.py
```

On Windows PowerShell use `.\bin\minivcs.exe` instead of `./bin/minivcs.exe`, and create the folder
first with `New-Item -ItemType Directory -Force -Name bin`.

## Benchmark Summary

Measured with `-O2`, `std::chrono::steady_clock`. Full data is in `results/results.csv`.

**N = 100,000, sorted order**

| Structure | Insert (ms) | Height | Lookup hit (ms/op) | Range 1000 (ms/op) | Mixed 10k (ms) |
|---|---:|---:|---:|---:|---:|
| Sorted Array | 80.1 | 1 | 0.00027 | 0.0514 | 15,719.2 |
| AVL Tree | **56.1** | 17 | 0.00061 | 0.0399 | 31.0 |
| B+ Tree | 68.0 | **4** | 0.00038 | **0.0100** | **19.2** |

**N = 100,000, random order** (Sorted Array skipped: O(n²))

| Structure | Insert (ms) | Height | Lookup hit (ms/op) | Range 1000 (ms/op) | Mixed 10k (ms) |
|---|---:|---:|---:|---:|---:|
| AVL Tree | **125.6** | 20 | 0.00070 | 0.0773 | 33.2 |
| B+ Tree | 218.5 | **4** | **0.00022** | **0.0154** | **24.9** |

**N = 50,000, random order**

| Structure | Insert (ms) | Height | Memory (MB) | Mixed 10k (ms) |
|---|---:|---:|---:|---:|
| Sorted Array | 40,973.8 | 1 | 13.79 | 7,699.8 |
| AVL Tree | **66.7** | 19 | **12.68** | 34.2 |
| B+ Tree | 144.4 | **4** | 15.64 | **18.2** |

Plots are generated in `results/plots/` (insert, lookup, range, mixed workload, memory and height,
for both orders).

## Key Findings

- **Worst:** the **Sorted Array** under random updates. At N = 50,000 it needed about 41 seconds to
  insert, roughly 600 times slower than AVL, because every insert shifts O(n) elements.
- **Best for reads:** the **B+ Tree**. Its height is 4 against 17–20 for AVL, giving about 3.2×
  faster lookups and about 5× faster 1,000-record range queries (N = 100k, random), thanks to
  linked leaves.
- **Best for inserts and memory:** the **AVL Tree**. It inserts faster than the B+ Tree and uses
  less memory (25.4 MB against 31.3 MB random and 40.4 MB sorted).
- **Verdict:** B+ Tree is the best choice for lookup- and range-heavy workloads such as commit
  logs; AVL is preferable when insert speed and memory matter most; the Sorted Array is only
  suitable for small or mostly read-only data.

## Limitations and Future Work

- Synthetic data only (no real Git history).
- B+ Tree deletion is **lazy** (entries are removed from leaves; no merge or borrow).
- Sorted Array random insertion was run up to N = 50,000 (N = 100,000 skipped because of O(n²) cost).
- No on-disk persistence; the version-control commands (`init`, `commit`, `log`, `branch`) are
  future work. This submission focuses on the index comparison.
- Future work: B+ Tree merge/borrow on delete, disk-backed pages, real repository data.

## Tools and AI Declaration

- **C++17**: all three data structures, the benchmark harness and the loader are written from scratch
  (no standard-library containers inside the structures; `std::vector` is used only for I/O and
  result lists).
- **Python (pandas, matplotlib):** dataset generation and plots only.
- An AI assistant (Claude, by Anthropic) was used for planning, code drafting, debugging and
  drafting the report. The student reviewed and tested the code.
- No external datasets were used.
