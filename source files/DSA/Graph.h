// Graph.h
// An undirected, weighted graph stored as an adjacency list.
#pragma once
#include "DynamicArray.h"
#include "Queue.h"

struct Edge {
    int to;
    double weight;
    Edge(int t = 0, double w = 0) : to(t), weight(w) {}
};

class Graph {
    DynamicArray<DynamicArray<Edge> > neighbours;
    int vertexCount;

    // Walks as deep as possible from one vertex.
    void depthFirst(int vertex, DynamicArray<int>& visited, DynamicArray<int>& order) const {
        visited[vertex] = 1;
        order.pushBack(vertex);
        for (int i = 0; i < neighbours[vertex].getSize(); i++) {
            int next = neighbours[vertex][i].to;
            if (!visited[next]) depthFirst(next, visited, order);
        }
    }

public:
    Graph(int vertices = 0) : vertexCount(vertices) {
        for (int i = 0; i < vertices; i++) neighbours.pushBack(DynamicArray<Edge>());
    }

    int getVertexCount() const { return vertexCount; }

    int getEdgeCount() const {
        int total = 0;
        for (int i = 0; i < vertexCount; i++) total += neighbours[i].getSize();
        return total / 2;
    }

    // Connects two vertices in both directions.
    void addEdge(int from, int to, double weight) {
        neighbours[from].pushBack(Edge(to, weight));
        neighbours[to].pushBack(Edge(from, weight));
    }

    const DynamicArray<Edge>& edgesOf(int vertex) const { return neighbours[vertex]; }

    // Breadth-first search: visits the vertices level by level.
    DynamicArray<int> breadthFirst(int start) const {
        DynamicArray<int> order;
        DynamicArray<int> visited;
        for (int i = 0; i < vertexCount; i++) visited.pushBack(0);

        Queue<int> waiting(vertexCount);
        waiting.enqueue(start);
        visited[start] = 1;
        while (!waiting.isEmpty()) {
            int vertex = waiting.dequeue();
            order.pushBack(vertex);
            for (int i = 0; i < neighbours[vertex].getSize(); i++) {
                int next = neighbours[vertex][i].to;
                if (!visited[next]) {
                    visited[next] = 1;
                    waiting.enqueue(next);
                }
            }
        }
        return order;
    }

    // Depth-first search: follows one path as far as it goes.
    DynamicArray<int> depthFirstSearch(int start) const {
        DynamicArray<int> order;
        DynamicArray<int> visited;
        for (int i = 0; i < vertexCount; i++) visited.pushBack(0);
        depthFirst(start, visited, order);
        return order;
    }

    // Counts the groups of vertices that are connected to each other.
    int countComponents() const {
        int components = 0;
        DynamicArray<int> visited;
        for (int i = 0; i < vertexCount; i++) visited.pushBack(0);

        for (int start = 0; start < vertexCount; start++) {
            if (visited[start]) continue;
            components++;
            DynamicArray<int> order;
            depthFirst(start, visited, order);
        }
        return components;
    }
};
