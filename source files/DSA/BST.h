// BST.h
// A binary search tree. The key is a number and the value is a row number.
#pragma once
#include "DynamicArray.h"

struct BSTNode {
    double key;
    int row;
    BSTNode* left;
    BSTNode* right;
    BSTNode(double k, int r) : key(k), row(r), left(0), right(0) {}
};

class BST {
    BSTNode* root;
    int count;

    void destroy(BSTNode* node) {
        if (node == 0) return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

    int heightOf(BSTNode* node) const {
        if (node == 0) return 0;
        int leftHeight = heightOf(node->left);
        int rightHeight = heightOf(node->right);
        return 1 + (leftHeight > rightHeight ? leftHeight : rightHeight);
    }

    // Collects the rows of all keys between low and high.
    void collectRange(BSTNode* node, double low, double high, DynamicArray<int>& rows) const {
        if (node == 0) return;
        if (node->key >= low) collectRange(node->left, low, high, rows);
        if (node->key >= low && node->key <= high) rows.pushBack(node->row);
        if (node->key <= high) collectRange(node->right, low, high, rows);
    }

public:
    BST() : root(0), count(0) {}
    ~BST() { destroy(root); }

    // Adds a key. A key that is already in the tree is not added again.
    void insert(double key, int row) {
        BSTNode* fresh = new BSTNode(key, row);
        if (root == 0) {
            root = fresh;
            count++;
            return;
        }
        BSTNode* node = root;
        while (true) {
            if (key < node->key) {
                if (node->left == 0) { node->left = fresh; count++; return; }
                node = node->left;
            } else if (key > node->key) {
                if (node->right == 0) { node->right = fresh; count++; return; }
                node = node->right;
            } else {
                delete fresh;
                return;
            }
        }
    }

    // Looks for a key. Returns true and writes the row when it is found.
    bool find(double key, int& row, int& compares) const {
        BSTNode* node = root;
        while (node != 0) {
            compares++;
            if (key == node->key) {
                row = node->row;
                return true;
            }
            node = key < node->key ? node->left : node->right;
        }
        return false;
    }

    // Writes the rows of all keys between low and high.
    void rangeQuery(double low, double high, DynamicArray<int>& rows) const {
        collectRange(root, low, high, rows);
    }

    int getHeight() const { return heightOf(root); }
    int getCount() const { return count; }

    // Removes every node.
    void clear() {
        destroy(root);
        root = 0;
        count = 0;
    }
};
