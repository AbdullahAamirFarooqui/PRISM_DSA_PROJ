// IndexEngine.cpp
// The code behind IndexEngine.h.
#include "IndexEngine.h"
#include "../Core/Utils.h"

void ColumnIndex::build(const Dataset& data, int columnIndex) {
    // The tree is rebuilt from the start, so the old nodes are replaced.
    tree.clear();
    columnName = data.column(columnIndex).name;

    double start = nowMs();
    for (int r = 0; r < data.rowCount(); r++) {
        double value = 0;
        if (toDouble(data.column(columnIndex).cells[r], value)) tree.insert(value, r);
    }
    buildMs = nowMs() - start;
}

bool ColumnIndex::search(double key, int& row, int& compares) const {
    return tree.find(key, row, compares);
}

void ColumnIndex::rangeQuery(double low, double high, DynamicArray<int>& rows) const {
    rows.clear();
    tree.rangeQuery(low, high, rows);
}
