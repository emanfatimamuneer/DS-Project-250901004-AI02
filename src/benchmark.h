#pragma once
#include "csv_loader.h"
#include "sorted_array.h"
#include "avl_tree.h"
#include "b_plus_tree.h"
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <memory>
#include <random>
#include <string>
#include <vector>
#include <filesystem>
// Time one operation group and write a CSV row
template <class F>
void timed(std::ofstream& csv, IIndex& idx, size_t n, const std::string& order,
           const std::string& op, size_t ops, F fn) {
    idx.stats.reset();
    auto t0 = std::chrono::steady_clock::now();
    fn();
    auto t1 = std::chrono::steady_clock::now();
    double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    double mb = static_cast<double>(idx.memoryBytes()) / (1024.0 * 1024.0);

    csv << idx.name() << ',' << n << ',' << order << ',' << op << ',' << ops << ','
        << ms << ',' << ms / static_cast<double>(ops) << ','
        << idx.stats.comparisons << ',' << idx.stats.nodeAccesses << ','
        << mb << ',' << idx.height() << '\n';
    csv.flush();
    std::cout << "  " << op << ": " << ms << " ms\n";
}

inline void runOne(IIndex& idx, const std::vector<Commit>& sorted,
                   const std::vector<Commit>& ins, const std::string& order,
                   std::ofstream& csv) {
    const size_t n = sorted.size();
    const size_t Q = 10000;
    std::mt19937_64 rng(123);              // same seed for every structure
    volatile size_t sink = 0;              // stops the compiler removing the work

    timed(csv, idx, n, order, "insert", n, [&] {
        for (const Commit& c : ins) idx.insert(c);
    });

    timed(csv, idx, n, order, "traversal", 1, [&] {
        sink = sink + idx.range(sorted.front().key, sorted.back().key).size();
    });

    // lookup keys
    std::vector<uint64_t> hit, miss;
    for (size_t i = 0; i < Q; i++) hit.push_back(sorted[rng() % n].key);
    while (miss.size() < Q) {
        size_t i = rng() % (n - 1);
        uint64_t k = sorted[i].key + 1;
        if (sorted[i + 1].key != k) miss.push_back(k);   // guaranteed absent
    }

    timed(csv, idx, n, order, "lookup_hit", Q, [&] {
        for (uint64_t k : hit) if (idx.find(k)) sink = sink + 1;
    });
    timed(csv, idx, n, order, "lookup_miss", Q, [&] {
        for (uint64_t k : miss) if (idx.find(k)) sink = sink + 1;
    });

    // range queries
    const size_t windows[3] = {100, 1000, 10000};
    for (size_t w0 : windows) {
        size_t w = std::min(w0, n / 2);
        timed(csv, idx, n, order, "range_" + std::to_string(w0), 100, [&] {
            for (int q = 0; q < 100; q++) {
                size_t s = rng() % (n - w);
                sink = sink + idx.range(sorted[s].key, sorted[s + w - 1].key).size();
            }
        });
    }

    // mixed workload: 40% lookup, 25% insert, 20% range, 15% delete
    timed(csv, idx, n, order, "mixed", 10000, [&] {
        for (int op = 0; op < 10000; op++) {
            int r = static_cast<int>(rng() % 100);
            size_t i = rng() % (n - 1);
            if (r < 40) {
                if (idx.find(sorted[i].key)) sink = sink + 1;
            } else if (r < 65) {
                Commit c = sorted[i];
                c.key += 1;                              // new key in a random position
                idx.insert(c);
            } else if (r < 85) {
                size_t j = std::min(i + 99, n - 1);
                sink = sink + idx.range(sorted[i].key, sorted[j].key).size();
            } else {
                idx.remove(sorted[i].key);
            }
        }
    });

    // delete 10% of the records
    std::vector<size_t> perm(n);
    for (size_t i = 0; i < n; i++) perm[i] = i;
    std::shuffle(perm.begin(), perm.end(), rng);
    timed(csv, idx, n, order, "delete", n / 10, [&] {
        for (size_t i = 0; i < n / 10; i++) idx.remove(sorted[perm[i]].key);
    });
}

inline int runBenchmark(const std::string& path) {
    std::vector<Commit> all = loadCommits(path);

    std::cout << "Loaded " << all.size() << " records\n";

    if (all.size() < 10000) {
        std::cerr << "Dataset too small.\n";
        return 1;
    }

    // Create results folder if it does not exist
    std::filesystem::create_directories("results");

    // Create CSV file
    std::string outputPath =
        (std::filesystem::current_path() / "results" / "results.csv").string();

    std::cout << "Saving CSV to: " << outputPath << "\n";

    std::ofstream csv(outputPath);

    if (!csv.is_open()) {
        std::cerr << "ERROR: Cannot create results.csv\n";
        return 1;
    }

    csv << "structure,N,order,operation,ops,time_ms,ms_per_op,"
           "comparisons,node_accesses,memory_mb,height\n";

    // Keep the rest of your existing benchmark code unchanged
    csv << "structure,N,order,operation,ops,time_ms,ms_per_op,"
           "comparisons,node_accesses,memory_mb,height\n";

    const size_t sizes[4] = {10000, 25000, 50000, 100000};
    const char* orders[2] = {"sorted", "random"};
    std::mt19937_64 shufRng(7);

    for (size_t n : sizes) {
        if (n > all.size()) continue;
        std::vector<Commit> sorted(all.begin(), all.begin() + static_cast<long>(n));
        for (const char* order : orders) {
            std::vector<Commit> ins = sorted;
            if (std::string(order) == "random") std::shuffle(ins.begin(), ins.end(), shufRng);

            for (int s = 0; s < 3; s++) {
                std::unique_ptr<IIndex> idx;
                if (s == 0) {
                    if (std::string(order) == "random" && n > 50000) {
                        std::cout << "Skipping SortedArray random N=" << n << " (O(n^2))\n";
                        continue;
                    }
                    idx = std::make_unique<SortedArrayIndex>();
                } else if (s == 1) idx = std::make_unique<AVLIndex>();
                else idx = std::make_unique<BPlusTreeIndex>();

                std::cout << idx->name() << " N=" << n << " " << order << "\n";
                runOne(*idx, sorted, ins, order, csv);
            }
        }
    }
    std::cout << "Done. See results/results.csv\n";
    return 0;
}