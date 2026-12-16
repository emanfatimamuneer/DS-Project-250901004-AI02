#pragma once
#include "iindex.h"

class SortedArrayIndex : public IIndex {
    Commit* data_ = nullptr;
    size_t size_ = 0;
    size_t cap_ = 0;

    void grow() {
        size_t newCap = cap_ == 0 ? 16 : cap_ * 2;
        Commit* nd = new Commit[newCap];
        for (size_t i = 0; i < size_; i++) nd[i] = data_[i];
        delete[] data_;
        data_ = nd;
        cap_ = newCap;
    }

    // first position whose key >= k
    size_t lowerBound(uint64_t k) {
        size_t lo = 0, hi = size_;
        while (lo < hi) {
            size_t mid = lo + (hi - lo) / 2;
            stats.comparisons++;
            if (data_[mid].key < k) lo = mid + 1;
            else hi = mid;
        }
        return lo;
    }

public:
    ~SortedArrayIndex() { delete[] data_; }

    std::string name() const override { return "SortedArray"; }

    bool insert(const Commit& c) override {
        size_t pos = lowerBound(c.key);
        if (pos < size_ && data_[pos].key == c.key) return false;
        if (size_ == cap_) grow();
        for (size_t i = size_; i > pos; i--) data_[i] = data_[i - 1];  // shift right: O(n)
        data_[pos] = c;
        size_++;
        return true;
    }

    const Commit* find(uint64_t key) override {
        size_t pos = lowerBound(key);
        if (pos < size_ && data_[pos].key == key) return &data_[pos];
        return nullptr;
    }

    bool remove(uint64_t key) override {
        size_t pos = lowerBound(key);
        if (pos >= size_ || data_[pos].key != key) return false;
        for (size_t i = pos; i + 1 < size_; i++) data_[i] = data_[i + 1];  // shift left: O(n)
        size_--;
        return true;
    }

    std::vector<const Commit*> range(uint64_t low, uint64_t high) override {
        std::vector<const Commit*> out;
        for (size_t i = lowerBound(low); i < size_ && data_[i].key <= high; i++)
            out.push_back(&data_[i]);
        return out;
    }

    size_t size() const override { return size_; }

    size_t memoryBytes() const override {
        size_t total = cap_ * sizeof(Commit);
        for (size_t i = 0; i < size_; i++)
            total += data_[i].id.capacity() + data_[i].author.capacity() +
                     data_[i].branch.capacity() + data_[i].parent_id.capacity();
        return total;
    }

    int height() const override { return 1; }
};