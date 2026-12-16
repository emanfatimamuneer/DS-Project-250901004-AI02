#pragma once
#include <cstdint>
// for comparision matrix and node access matrix also
struct Stats {
    uint64_t comparisons = 0;
    uint64_t nodeAccesses = 0;
    void reset() { comparisons = 0; nodeAccesses = 0; }
};