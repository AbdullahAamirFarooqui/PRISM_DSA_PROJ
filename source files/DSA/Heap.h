// Heap.h
// A binary heap stored in an array. It can work as a max-heap or as a min-heap.
#pragma once
#include "DynamicArray.h"

template <typename T>
class Heap {
    DynamicArray<T> items;
    bool maxHeap;

    // Tells whether a belongs above b.
    bool before(const T& a, const T& b) const {
        return maxHeap ? a > b : a < b;
    }

    void swapItems(int i, int j) {
        T temp = items[i];
        items[i] = items[j];
        items[j] = temp;
    }

    // Moves a value up until its parent is above it.
    void siftUp(int index) {
        while (index > 0) {
            int parent = (index - 1) / 2;
            if (!before(items[index], items[parent])) break;
            swapItems(index, parent);
            index = parent;
        }
    }

    // Moves a value down until both children are below it.
    void siftDown(int index) {
        int n = items.getSize();
        while (true) {
            int best = index;
            int left = 2 * index + 1;
            int right = 2 * index + 2;
            if (left < n && before(items[left], items[best])) best = left;
            if (right < n && before(items[right], items[best])) best = right;
            if (best == index) break;
            swapItems(index, best);
            index = best;
        }
    }

public:
    Heap(bool isMaxHeap = true) : maxHeap(isMaxHeap) {}

    void push(const T& value) {
        items.pushBack(value);
        siftUp(items.getSize() - 1);
    }

    // Removes and returns the top value. Check isEmpty() first.
    T pop() {
        T top = items[0];
        items[0] = items[items.getSize() - 1];
        items.popBack();
        if (!items.isEmpty()) siftDown(0);
        return top;
    }

    bool isEmpty() const { return items.isEmpty(); }
    int getSize() const { return items.getSize(); }
};
