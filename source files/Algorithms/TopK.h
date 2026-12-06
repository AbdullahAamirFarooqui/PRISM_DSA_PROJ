// TopK.h
// Finds the K largest or smallest values with a heap.
#pragma once
#include "../DSA/DynamicArray.h"
#include "../DSA/Heap.h"

struct RowValue {
    double value;
    int row;
};

inline bool operator<(const RowValue& a, const RowValue& b) { return a.value < b.value; }
inline bool operator>(const RowValue& a, const RowValue& b) { return a.value > b.value; }

// Writes the row numbers of the K best values into rows, best one first.
inline void topK(const DynamicArray<RowValue>& items, int k, bool largest,
                 DynamicArray<int>& rows) {
    rows.clear();
    Heap<RowValue> heap(largest);
    for (int i = 0; i < items.getSize(); i++) heap.push(items[i]);

    for (int i = 0; i < k && !heap.isEmpty(); i++) rows.pushBack(heap.pop().row);
}
