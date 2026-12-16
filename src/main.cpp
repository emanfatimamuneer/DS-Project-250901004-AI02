// loading csv file and parsing it into vector of commits
// function starts with main and takes 
//command line arguments argc and char** argv refers to vectorof 
//strings
#include<iostream>
#include "csv_loader.h"
#include "sorted_array.h"
#include <chrono>

int main(int argc, char** argv) {
    std::string path = argc > 1 ? argv[1] : "..\\data\\commits_100k.csv";
    auto v = loadCommits(path);
    std::cout << "Loaded " << v.size() << " records\n";

    SortedArrayIndex idx;
    auto t0 = std::chrono::steady_clock::now();
    for (auto& c : v) idx.insert(c);
    auto t1 = std::chrono::steady_clock::now();
    double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

    std::cout << idx.name() << ": inserted " << idx.size() << " in " << ms << " ms\n";

    const Commit* f = idx.find(v[500].key);
    std::cout << "find v[500]: " << (f ? "FOUND" : "MISSING") << "\n";
    std::cout << "find fake key: " << (idx.find(1) ? "FOUND" : "MISSING") << "\n";

    auto r = idx.range(v[100].key, v[200].key);
    std::cout << "range(100..200) returned " << r.size() << " (expected 101)\n";

    std::cout << "remove v[500]: " << (idx.remove(v[500].key) ? "OK" : "FAIL") << "\n";
    std::cout << "size after remove: " << idx.size() << "\n";
    std::cout << "memory: " << static_cast<double>(idx.memoryBytes()) / (1024.0 * 1024.0) << " MB\n";
    return 0;
}

// ? means check condition if first correct then return first
// value otherwise second value short form of if else statement