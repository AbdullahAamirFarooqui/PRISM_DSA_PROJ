// test_dsa.cpp
// Tests of the data structures.
#include "TestFramework.h"
#include "../src/DSA/DynamicArray.h"
#include "../src/DSA/LinkedList.h"
#include "../src/DSA/Stack.h"
#include "../src/DSA/Queue.h"
#include "../src/DSA/Heap.h"
#include "../src/DSA/HashTable.h"
#include "../src/DSA/BST.h"
#include "../src/DSA/Graph.h"

TEST(DynamicArray_GrowsAndCopies) {
    DynamicArray<int> a;
    CHECK(a.isEmpty());
    for (int i = 0; i < 10; i++) a.pushBack(i * 2);
    CHECK_EQ(a.getSize(), 10);
    CHECK_EQ(a[3], 6);
    a.removeAt(0);
    CHECK_EQ(a.getSize(), 9);
    CHECK_EQ(a[0], 2);
    a.popBack();
    CHECK_EQ(a.getSize(), 8);

    DynamicArray<int> copy = a;      // a copy is independent
    copy[0] = 99;
    CHECK_EQ(a[0], 2);
    DynamicArray<int> assigned;
    assigned = a;
    CHECK_EQ(assigned.getSize(), 8);
    assigned.clear();
    CHECK(assigned.isEmpty());
}

TEST(LinkedList_KeepsOrder) {
    LinkedList<int> list;
    list.pushBack(1);
    list.pushBack(2);
    list.pushBack(3);
    CHECK_EQ(list.getSize(), 3);

    int sum = 0;
    LinkedList<int>::Node* node = list.first();
    while (node != 0) {
        sum += node->value;
        node = node->next;
    }
    CHECK_EQ(sum, 6);

    list.clear();
    CHECK_EQ(list.getSize(), 0);
    CHECK(list.first() == 0);
}

TEST(Stack_LastInFirstOut) {
    Stack<int> s;
    CHECK(s.isEmpty());
    s.push(1);
    s.push(2);
    s.push(3);
    CHECK_EQ(s.getSize(), 3);
    CHECK_EQ(s.pop(), 3);
    CHECK_EQ(s.pop(), 2);
    CHECK_EQ(s.pop(), 1);
    CHECK(s.isEmpty());
}

TEST(Queue_FirstInFirstOut) {
    Queue<int> q(3);
    q.enqueue(1);
    q.enqueue(2);
    q.enqueue(3);
    CHECK(q.isFull());
    q.enqueue(4);                 // the queue is full, so 4 is not added
    CHECK_EQ(q.dequeue(), 1);
    q.enqueue(4);                 // now there is room again
    CHECK_EQ(q.dequeue(), 2);
    CHECK_EQ(q.dequeue(), 3);
    CHECK_EQ(q.dequeue(), 4);
    CHECK(q.isEmpty());
}

TEST(Heap_MaxAndMin) {
    Heap<int> maxHeap(true);
    maxHeap.push(5);
    maxHeap.push(1);
    maxHeap.push(9);
    maxHeap.push(3);
    CHECK_EQ(maxHeap.pop(), 9);
    CHECK_EQ(maxHeap.pop(), 5);
    CHECK_EQ(maxHeap.getSize(), 2);

    Heap<int> minHeap(false);
    minHeap.push(5);
    minHeap.push(1);
    minHeap.push(9);
    CHECK_EQ(minHeap.pop(), 1);
    CHECK_EQ(minHeap.pop(), 5);
    CHECK_EQ(minHeap.pop(), 9);
    CHECK(minHeap.isEmpty());
}

TEST(HashTable_FindsAndCounts) {
    HashTable table(7);
    CHECK(table.find("apple") == 0);
    table.getOrInsert("apple")++;
    table.getOrInsert("apple")++;
    table.getOrInsert("pear")++;
    CHECK_EQ(table.getSize(), 2);
    CHECK_EQ(*table.find("apple"), 2);
    CHECK_EQ(*table.find("pear"), 1);
    CHECK(table.find("plum") == 0);
    CHECK(table.countCollisions() >= 0);
}

TEST(BST_SearchHeightAndRange) {
    BST tree;
    tree.insert(5.0, 0);
    tree.insert(3.0, 1);
    tree.insert(8.0, 2);
    tree.insert(3.0, 3);           // a repeated key is not stored twice
    CHECK_EQ(tree.getCount(), 3);
    CHECK_EQ(tree.getHeight(), 2);

    int row = -1, compares = 0;
    CHECK(tree.find(8.0, row, compares));
    CHECK_EQ(row, 2);
    CHECK(!tree.find(4.0, row, compares));

    DynamicArray<int> rows;
    tree.rangeQuery(3.0, 5.0, rows);
    CHECK_EQ(rows.getSize(), 2);

    tree.clear();
    CHECK_EQ(tree.getCount(), 0);
    CHECK_EQ(tree.getHeight(), 0);
}

TEST(Graph_BfsDfsAndComponents) {
    Graph g(5);
    g.addEdge(0, 1, 0.9);
    g.addEdge(1, 2, 0.8);
    g.addEdge(3, 4, 0.7);
    CHECK_EQ(g.getVertexCount(), 5);
    CHECK_EQ(g.getEdgeCount(), 3);
    CHECK_EQ(g.countComponents(), 2);
    CHECK_EQ(g.edgesOf(1).getSize(), 2);

    DynamicArray<int> bfs = g.breadthFirst(0);
    CHECK_EQ(bfs.getSize(), 3);
    CHECK_EQ(bfs[0], 0);
    CHECK_EQ(bfs[1], 1);
    CHECK_EQ(bfs[2], 2);

    DynamicArray<int> dfs = g.depthFirstSearch(0);
    CHECK_EQ(dfs.getSize(), 3);
    CHECK_EQ(dfs[2], 2);

    CHECK_EQ(g.breadthFirst(3).getSize(), 2);
}
