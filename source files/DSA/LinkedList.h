// LinkedList.h
// A singly linked list. The history log uses it to keep the actions in order.
#pragma once

template <typename T>
class LinkedList {
public:
    struct Node {
        T value;
        Node* next;
        Node(const T& v) : value(v), next(0) {}
    };

private:
    Node* head;
    Node* tail;
    int size;

public:
    LinkedList() : head(0), tail(0), size(0) {}

    ~LinkedList() { clear(); }

    // Adds a value at the end of the list.
    void pushBack(const T& value) {
        Node* node = new Node(value);
        if (head == 0) {
            head = node;
            tail = node;
        } else {
            tail->next = node;
            tail = node;
        }
        size++;
    }

    // The first node, so that the caller can walk through the list.
    Node* first() const { return head; }

    int getSize() const { return size; }

    // Deletes every node.
    void clear() {
        while (head != 0) {
            Node* next = head->next;
            delete head;
            head = next;
        }
        tail = 0;
        size = 0;
    }
};
