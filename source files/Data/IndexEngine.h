// IndexEngine.h
// An index of one numeric column, built as a binary search tree.
#pragma once
#include <string>
#include "../DSA/BST.h"
#include "Dataset.h"

class ColumnIndex {
    BST tree;
    std::string columnName;
    double buildMs;

public:
    ColumnIndex() : buildMs(0) {}

    // Builds the tree from the numbers of the column.
    void build(const Dataset& data, int columnIndex);

    // Looks for a value. Returns true and writes the row when it is found.
    bool search(double key, int& row, int& compares) const;

    // Writes the rows of all values between low and high.
    void rangeQuery(double low, double high, DynamicArray<int>& rows) const;

    bool isBuilt() const { return tree.getCount() > 0; }
    std::string getColumnName() const { return columnName; }
    int getHeight() const { return tree.getHeight(); }
    int getKeyCount() const { return tree.getCount(); }
    double getBuildMs() const { return buildMs; }

    // Removes the index.
    void clear() {
        tree.clear();
        columnName = "";
        buildMs = 0;
    }
};
