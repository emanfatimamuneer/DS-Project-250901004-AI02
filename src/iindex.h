#pragma once
#include "commit.h"
#include "stats.h"
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
using namespace std;
class IIndex {
public:
    virtual ~IIndex() {

    }
    virtual string name() const = 0;
    virtual bool insert(const Commit& c) = 0;            // false if key already exists
    virtual const Commit* find(uint64_t key) = 0;        // nullptr if not found
    virtual bool remove(uint64_t key) = 0;               // false if not found
    // all commits with low <= key <= high, in key order
    virtual std::vector<const Commit*> range(uint64_t low, uint64_t high) = 0;
    virtual size_t size() const = 0;
    virtual size_t memoryBytes() const = 0;
    virtual int height() const = 0;
    Stats stats;
};