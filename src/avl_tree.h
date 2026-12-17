
#pragma once
#include "iindex.h"
#include <algorithm>
// class declaration for AVL tree index implementation
class AVLIndex : public IIndex {

    struct Node {
        Commit c;
        Node* left;
        Node* right;
        int h;

        Node(const Commit& data) {
            c = data;
            left = nullptr;
            right = nullptr;
            h = 1;
        }
    };

    Node* root = nullptr;
    size_t count = 0;

    // Get height of a node
    static int getHeight (Node* n) {
        if (n == nullptr)
            return 0;

        return n->h;
    }

    // Update height
    void updateHeight(Node* n) {
        n->h = 1 + max(getHeight(n->left), getHeight(n->right));
    }

    // Calculate balance factor
    static int getBalance(Node* n) {
        if (n == nullptr)
            return 0;

        return getHeight(n->left) - getHeight(n->right);
    }

    // Right rotation (LL case)
    Node* rotateRight(Node* y) {
        Node* x = y->left;

        y->left = x->right;
        x->right = y;

        updateHeight(y);
        updateHeight(x);

        return x;
    }

    // Left rotation (RR case)
    Node* rotateLeft(Node* x) {
        Node* y = x->right;

        x->right = y->left;
        y->left = x;

        updateHeight(x);
        updateHeight(y);

        return y;
    }

    // Balance the AVL tree
    Node* balanceTree(Node* n) {

        updateHeight(n);

        int b = getBalance(n);

        // Left heavy
        if (b > 1) {

            // LR case
            if (getBalance(n->left) < 0)
                n->left = rotateLeft(n->left);

            return rotateRight(n);
        }

        // Right heavy
        if (b < -1) {

            // RL case
            if (getBalance(n->right) > 0)
                n->right = rotateRight(n->right);

            return rotateLeft(n);
        }

        return n;
    }

    // Insert a node recursively
    Node* insertNode(Node* n, const Commit& c, bool& inserted) {

        if (n == nullptr) {
            inserted = true;
            return new Node(c);
        }

        stats.nodeAccesses++;
        stats.comparisons++;

        if (c.key < n->c.key) {
            n->left = insertNode(n->left, c, inserted);
        }
        else if (c.key > n->c.key) {
            n->right = insertNode(n->right, c, inserted);
        }
        else {
            inserted = false;
            return n;
        }

        return balanceTree(n);
    }

    // Find the smallest node
    Node* findMin(Node* n) {
        while (n->left != nullptr)
            n = n->left;

        return n;
    }

    // Delete a node recursively
    Node* deleteNode(Node* n, uint64_t key, bool& removed) {

        if (n == nullptr) {
            removed = false;
            return nullptr;
        }

        stats.nodeAccesses++;
        stats.comparisons++;

        if (key < n->c.key) {
            n->left = deleteNode(n->left, key, removed);
        }
        else if (key > n->c.key) {
            n->right = deleteNode(n->right, key, removed);
        }
        else {

            removed = true;

            // Node has zero or one child
            if (n->left == nullptr || n->right == nullptr) {

                Node* child;

                if (n->left != nullptr)
                    child = n->left;
                else
                    child = n->right;

                delete n;

                return child;
            }

            // Node has two children
            Node* successor = findMin(n->right);

            n->c = successor->c;

            bool dummy = false;

            n->right = deleteNode(n->right, successor->c.key, dummy);
        }

        return balanceTree(n);
    }

    // Find all keys within a given range
    void rangeSearch(Node* n, uint64_t low, uint64_t high,
                     vector<const Commit*>& result) {

        if (n == nullptr)
            return;

        stats.nodeAccesses++;

        if (low < n->c.key)
            rangeSearch(n->left, low, high, result);

        if (n->c.key >= low && n->c.key <= high)
            result.push_back(&n->c);

        if (n->c.key < high)
            rangeSearch(n->right, low, high, result);
    }

    // Calculate memory used by the tree
    size_t calculateMemory(Node* n) const{

        if (n == nullptr)
            return 0;

        return sizeof(Node)
             + n->c.id.capacity()
             + n->c.author.capacity()
             + n->c.branch.capacity()
             + n->c.parent_id.capacity()
             + calculateMemory(n->left)
             + calculateMemory(n->right);
    }

    // Delete all nodes
    void freeTree(Node* n) {

        if (n == nullptr)
            return;

        freeTree(n->left);
        freeTree(n->right);

        delete n;
    }

public:

    // Destructor
    ~AVLIndex() {
        freeTree(root);
    }

    string name() const override {
        return "AVLTree";
    }

    // Insert
    bool insert(const Commit& c) override {

        bool inserted = false;

        root = insertNode(root, c, inserted);

        if (inserted)
            count++;

        return inserted;
    }

    // Search
    const Commit* find(uint64_t key) override {

        Node* n = root;

        while (n != nullptr) {

            stats.nodeAccesses++;
            stats.comparisons++;

            if (key < n->c.key)
                n = n->left;

            else if (key > n->c.key)
                n = n->right;

            else
                return &n->c;
        }

        return nullptr;
    }

    // Remove
    bool remove(uint64_t key) override {

        bool removed = false;

        root = deleteNode(root, key, removed);

        if (removed)
            count--;

        return removed;
    }

    // Range search
    vector<const Commit*> range(uint64_t low, uint64_t high) override {

        vector<const Commit*> result;

        rangeSearch(root, low, high, result);

        return result;
    }

    // Number of nodes
    size_t size() const override {
        return count;
    }

    // Memory usage
    size_t memoryBytes() const override {
        return calculateMemory(root);
    }

    // Tree height
    int height() const override {
        return getHeight(root);
    }
};
