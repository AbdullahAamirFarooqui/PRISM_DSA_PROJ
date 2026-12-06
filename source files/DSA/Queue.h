// Queue.h
// A circular-array queue (first in, first out). The breadth-first search uses it.
#pragma once

template <typename T>
class Queue {
    T* data;
    int capacity;
    int front;
    int count;

public:
    Queue(int cap = 16) : data(new T[cap]), capacity(cap), front(0), count(0) {}
    ~Queue() { delete[] data; }

    bool isEmpty() const { return count == 0; }
    bool isFull() const { return count == capacity; }

    // Adds a value at the back.
    void enqueue(const T& value) {
        if (isFull()) return;
        data[(front + count) % capacity] = value;
        count++;
    }

    // Removes and returns the front value. Check isEmpty() first.
    T dequeue() {
        T value = data[front];
        front = (front + 1) % capacity;
        count--;
        return value;
    }
};
