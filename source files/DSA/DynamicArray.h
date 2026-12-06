// DynamicArray.h
// A simple array that grows by itself when it becomes full.
#pragma once

template <typename T>
class DynamicArray {
    T* data;
    int size;
    int capacity;

    // Makes the array twice as big and copies the old values.
    void grow() {
        capacity = capacity * 2;
        T* bigger = new T[capacity];
        for (int i = 0; i < size; i++) bigger[i] = data[i];
        delete[] data;
        data = bigger;
    }

public:
    DynamicArray() : data(new T[4]), size(0), capacity(4) {}

    DynamicArray(const DynamicArray& other)
        : data(new T[other.capacity]), size(other.size), capacity(other.capacity) {
        for (int i = 0; i < size; i++) data[i] = other.data[i];
    }

    DynamicArray& operator=(const DynamicArray& other) {
        if (this == &other) return *this;
        delete[] data;
        capacity = other.capacity;
        size = other.size;
        data = new T[capacity];
        for (int i = 0; i < size; i++) data[i] = other.data[i];
        return *this;
    }

    ~DynamicArray() { delete[] data; }

    int getSize() const { return size; }
    bool isEmpty() const { return size == 0; }

    // Adds a value at the end.
    void pushBack(const T& value) {
        if (size == capacity) grow();
        data[size] = value;
        size++;
    }

    // Removes the last value.
    void popBack() {
        if (size > 0) size--;
    }

    T& operator[](int index) { return data[index]; }
    const T& operator[](int index) const { return data[index]; }

    // Removes the value at the given position.
    void removeAt(int index) {
        for (int i = index; i < size - 1; i++) data[i] = data[i + 1];
        size--;
    }

    void clear() { size = 0; }
};
