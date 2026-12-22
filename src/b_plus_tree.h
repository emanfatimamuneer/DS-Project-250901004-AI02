#pragma once
#include "iindex.h"

class BPlusTreeIndex : public IIndex {
    static const int MAXK = 32;   // max keys per node

    struct Node {
        bool leaf;
        int n;                      // number of keys
        uint64_t keys[MAXK + 1];    // +1 slot: temporary overflow before split
        explicit Node(bool l) : leaf(l), n(0) {}
    };

    struct Internal : Node {
        Node* child[MAXK + 2];
        Internal() : Node(false) {
            for (int i = 0; i < MAXK + 2; i++) child[i] = nullptr;
        }
    };

    struct Leaf : Node {
        Commit vals[MAXK + 1];
        Leaf* next;
        Leaf() : Node(true), next(nullptr) {}
    };

    Node* root_ = nullptr;
    size_t size_ = 0;

    // first index with keys[i] >= k
    int lowerBound(const uint64_t* keys, int n, uint64_t k) {
        int lo = 0, hi = n;
        while (lo < hi) {
            int mid = (lo + hi) / 2;
            stats.comparisons++;
            if (keys[mid] < k) lo = mid + 1;
            else hi = mid;
        }
        return lo;
    }

    // first index with keys[i] > k (used to choose a child)
    int upperBound(const uint64_t* keys, int n, uint64_t k) {
        int lo = 0, hi = n;
        while (lo < hi) {
            int mid = (lo + hi) / 2;
            stats.comparisons++;
            if (keys[mid] <= k) lo = mid + 1;
            else hi = mid;
        }
        return lo;
    }

    // go down to the leaf that should contain key k
    Leaf* findLeaf(uint64_t k) {
        Node* node = root_;
        while (node && !node->leaf) {
            stats.nodeAccesses++;
            Internal* in = static_cast<Internal*>(node);
            node = in->child[upperBound(in->keys, in->n, k)];
        }
        if (node) stats.nodeAccesses++;
        return static_cast<Leaf*>(node);
    }

    // Returns true if this node split. Then upKey and newRight describe the split.
    bool insertRec(Node* node, const Commit& c, bool& inserted,
                   uint64_t& upKey, Node*& newRight) {
        stats.nodeAccesses++;

        if (node->leaf) {
            Leaf* lf = static_cast<Leaf*>(node);
            int pos = lowerBound(lf->keys, lf->n, c.key);
            if (pos < lf->n && lf->keys[pos] == c.key) {   // duplicate
                inserted = false;
                return false;
            }
            for (int i = lf->n; i > pos; i--) {            // shift right
                lf->keys[i] = lf->keys[i - 1];
                lf->vals[i] = lf->vals[i - 1];
            }
            lf->keys[pos] = c.key;
            lf->vals[pos] = c;
            lf->n++;
            inserted = true;
            if (lf->n <= MAXK) return false;

            // split the leaf
            Leaf* r = new Leaf();
            int mid = lf->n / 2;
            for (int i = mid; i < lf->n; i++) {
                r->keys[i - mid] = lf->keys[i];
                r->vals[i - mid] = lf->vals[i];
            }
            r->n = lf->n - mid;
            lf->n = mid;
            r->next = lf->next;                            // keep leaf chain
            lf->next = r;
            upKey = r->keys[0];                            // COPIED up
            newRight = r;
            return true;
        }

        // internal node
        Internal* in = static_cast<Internal*>(node);
        int i = upperBound(in->keys, in->n, c.key);
        uint64_t childKey = 0;
        Node* childRight = nullptr;
        if (!insertRec(in->child[i], c, inserted, childKey, childRight)) return false;

        // child split: add childKey and childRight into this node
        for (int j = in->n; j > i; j--) {
            in->keys[j] = in->keys[j - 1];
            in->child[j + 1] = in->child[j];
        }
        in->keys[i] = childKey;
        in->child[i + 1] = childRight;
        in->n++;
        if (in->n <= MAXK) return false;

        // split the internal node
        Internal* r = new Internal();
        int mid = in->n / 2;
        upKey = in->keys[mid];                             // MOVED up
        r->n = in->n - mid - 1;
        for (int j = 0; j < r->n; j++) r->keys[j] = in->keys[mid + 1 + j];
        for (int j = 0; j <= r->n; j++) r->child[j] = in->child[mid + 1 + j];
        in->n = mid;
        newRight = r;
        return true;
    }

    static size_t memRec(const Node* node) {
        if (!node) return 0;
        if (node->leaf) {
            const Leaf* lf = static_cast<const Leaf*>(node);
            size_t total = sizeof(Leaf);
            for (int i = 0; i < lf->n; i++)
                total += lf->vals[i].id.capacity() + lf->vals[i].author.capacity() +
                         lf->vals[i].branch.capacity() + lf->vals[i].parent_id.capacity();
            return total;
        }
        const Internal* in = static_cast<const Internal*>(node);
        size_t total = sizeof(Internal);
        for (int i = 0; i <= in->n; i++) total += memRec(in->child[i]);
        return total;
    }

    static void freeRec(Node* node) {
        if (!node) return;
        if (node->leaf) {
            delete static_cast<Leaf*>(node);
            return;
        }
        Internal* in = static_cast<Internal*>(node);
        for (int i = 0; i <= in->n; i++) freeRec(in->child[i]);
        delete in;
    }

public:
    ~BPlusTreeIndex() { freeRec(root_); }

    std::string name() const override { return "BPlusTree"; }

    bool insert(const Commit& c) override {
        if (!root_) root_ = new Leaf();
        bool inserted = false;
        uint64_t upKey = 0;
        Node* newRight = nullptr;
        if (insertRec(root_, c, inserted, upKey, newRight)) {   // root split
            Internal* nr = new Internal();
            nr->keys[0] = upKey;
            nr->child[0] = root_;
            nr->child[1] = newRight;
            nr->n = 1;
            root_ = nr;
        }
        if (inserted) size_++;
        return inserted;
    }

    const Commit* find(uint64_t key) override {
        Leaf* lf = findLeaf(key);
        if (!lf) return nullptr;
        int pos = lowerBound(lf->keys, lf->n, key);
        if (pos < lf->n && lf->keys[pos] == key) return &lf->vals[pos];
        return nullptr;
    }

    // Lazy delete: remove from the leaf only, no merge or borrow.
    bool remove(uint64_t key) override {
        Leaf* lf = findLeaf(key);
        if (!lf) return false;
        int pos = lowerBound(lf->keys, lf->n, key);
        if (pos >= lf->n || lf->keys[pos] != key) return false;
        for (int i = pos; i + 1 < lf->n; i++) {
            lf->keys[i] = lf->keys[i + 1];
            lf->vals[i] = lf->vals[i + 1];
        }
        lf->n--;
        size_--;
        return true;
    }

    std::vector<const Commit*> range(uint64_t low, uint64_t high) override {
        std::vector<const Commit*> out;
        Leaf* lf = findLeaf(low);
        if (!lf) return out;
        int i = lowerBound(lf->keys, lf->n, low);
        while (lf) {
            for (; i < lf->n; i++) {
                if (lf->keys[i] > high) return out;
                out.push_back(&lf->vals[i]);
            }
            lf = lf->next;                    // follow linked leaves
            i = 0;
            if (lf) stats.nodeAccesses++;
        }
        return out;
    }

    size_t size() const override { return size_; }
    size_t memoryBytes() const override { return memRec(root_); }

    int height() const override {
        int h = 0;
        const Node* node = root_;
        while (node) {
            h++;
            if (node->leaf) break;
            node = static_cast<const Internal*>(node)->child[0];
        }
        return h;
    }
};