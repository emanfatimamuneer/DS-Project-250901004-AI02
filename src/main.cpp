// loading csv file and parsing it into vector of commits
// function starts with main and takes 
//command line arguments argc and char** argv refers to vectorof 
//strings

#include <iostream>
#include <algorithm>
#include <chrono>
#include <random>
#include "csv_loader.h"
#include "sorted_array.h"
#include "avl_tree.h"
#include "b_plus_tree.h"
#include "benchmark.h"

using namespace std;

double toMB(size_t bytes) {
    return static_cast<double>(bytes) / (1024.0 * 1024.0);
}

// Print FOUND / MISSING for a lookup
const char* status(const Commit* c) {
    return c ? "FOUND" : "MISSING";
}

void runTest(IIndex& idx, const vector<Commit>& shuffled,
             const vector<Commit>& sorted) {

    // Insert and time it
    auto start = chrono::steady_clock::now();
    for (const Commit& c : shuffled) idx.insert(c);
    auto end = chrono::steady_clock::now();
    double ms = chrono::duration<double, milli>(end - start).count();

    cout << "--- " << idx.name() << " ---\n";
    cout << "Inserted " << idx.size() << " in " << ms << " ms\n";
    cout << "Height: " << idx.height() << "\n";

    // Find tests
    cout << "Find existing key: " << status(idx.find(sorted[500].key)) << "\n";
    cout << "Find fake key: " << status(idx.find(1)) << "\n";

    // Range test (expected 101 results, in order)
    auto r = idx.range(sorted[100].key, sorted[200].key);
    bool ordered = true;
    for (size_t i = 1; i < r.size(); i++)
        if (r[i - 1]->key >= r[i]->key) ordered = false;
    cout << "Range returned " << r.size() << " (expected 101), in order: "
         << (ordered ? "YES" : "NO") << "\n";

    // Remove test
    bool removed = idx.remove(sorted[500].key);
    cout << "Remove: " << (removed ? "OK" : "FAIL") << "\n";
    cout << "Find after remove: " << status(idx.find(sorted[500].key))
         << " (expected MISSING)\n";
    cout << "Size after remove: " << idx.size() << "\n";
    cout << "Memory: " << toMB(idx.memoryBytes()) << " MB\n\n";
}

int main(int argc, char** argv) {
        if (argc > 1 && string(argv[1]) == "benchmark")
        return runBenchmark(argc > 2 ? argv[2] : "../data/commits_100k.csv");
    string path = (argc > 1) ? argv[1] : "../data/commits_100k.csv";

    vector<Commit> all = loadCommits(path);
    cout << "Loaded " << all.size() << " records\n";
    if (all.size() < 20000) {
        cout << "Dataset too small or missing. Run the generator first.\n";
        return 1;
    }

    mt19937_64 rng(7);

        // TEST 1: first 20,000 records, random order
    vector<Commit> sorted20(all.begin(), all.begin() + 20000);
    vector<Commit> shuffled20 = sorted20;
    shuffle(shuffled20.begin(), shuffled20.end(), rng);

    cout << "\n=== 20,000 records, random order ===\n";
    AVLIndex avl20;
    runTest(avl20, shuffled20, sorted20);
    BPlusTreeIndex bp20;
    runTest(bp20, shuffled20, sorted20);

    // TEST 2: full dataset, random order
    vector<Commit> shuffledAll = all;
    shuffle(shuffledAll.begin(), shuffledAll.end(), rng);

    cout << "=== Full dataset, random order ===\n";
    AVLIndex avlAll;
    runTest(avlAll, shuffledAll, all);
    BPlusTreeIndex bpAll;
    runTest(bpAll, shuffledAll, all);

    // TEST 3: full dataset, sorted order
    cout << "=== Full dataset, sorted order ===\n";
    AVLIndex avlSorted;
    runTest(avlSorted, all, all);
    BPlusTreeIndex bpSorted;
    runTest(bpSorted, all, all);

    // TEST 4: delete every 2nd record from the B+ Tree, then verify all
    cout << "=== B+ Tree delete check ===\n";
    int bad = 0;
    for (size_t i = 0; i < all.size(); i += 2) bpAll.remove(all[i].key);
    for (size_t i = 0; i < all.size(); i++) {
        bool found = bpAll.find(all[i].key) != nullptr;
        bool shouldExist = (i % 2 == 1) && i != 500;   // 500 was removed in TEST 2
        if (found != shouldExist) bad++;
    }
    cout << "Wrong lookups: " << bad << " (expected 0)\n";
    cout << "Size: " << bpAll.size() << "\n";

    return 0;
}

// ? means check condition if first correct then return first
// value otherwise second value short form of if else statement