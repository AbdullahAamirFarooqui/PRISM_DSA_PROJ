// Stack.h
// A stack (last in, first out) built on top of DynamicArray.
#pragma once
#include "DynamicArray.h"

template <typename T>
class Stack {
    DynamicArray<T> items;

public:
    void push(const T& value) { items.pushBack(value); }

    // Removes and returns the top value. Check isEmpty() first.
    T pop() {
        T value = items[items.getSize() - 1];
        items.popBack();
        return value;
    }

    bool isEmpty() const { return items.isEmpty(); }
    int getSize() const { return items.getSize(); }
    void clear() { items.clear(); }
};
