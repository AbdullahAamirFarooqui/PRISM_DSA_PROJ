// Sorting.h
// Five sorting algorithms for an array of numbers. Every function returns the
// number of comparisons it made, so the algorithms can be compared with each other.
#pragma once

inline void swapValues(double& a, double& b) {
    double temp = a;
    a = b;
    b = temp;
}

// Compares neighbours and swaps the ones that are in the wrong order.
inline int bubbleSort(double* a, int n) {
    int compares = 0;
    for (int i = 0; i < n - 1; i++)
        for (int j = 0; j < n - 1 - i; j++) {
            compares++;
            if (a[j] > a[j + 1]) swapValues(a[j], a[j + 1]);
        }
    return compares;
}

// Puts the smallest remaining value at the front.
inline int selectionSort(double* a, int n) {
    int compares = 0;
    for (int i = 0; i < n - 1; i++) {
        int smallest = i;
        for (int j = i + 1; j < n; j++) {
            compares++;
            if (a[j] < a[smallest]) smallest = j;
        }
        swapValues(a[i], a[smallest]);
    }
    return compares;
}

// Shifts every value to the right until its place is free.
inline int insertionSort(double* a, int n) {
    int compares = 0;
    for (int i = 1; i < n; i++) {
        double value = a[i];
        int j = i - 1;
        while (j >= 0) {
            compares++;
            if (a[j] <= value) break;
            a[j + 1] = a[j];
            j--;
        }
        a[j + 1] = value;
    }
    return compares;
}

// Merges two sorted parts of the array into one sorted part.
inline void mergeParts(double* a, int left, int middle, int right, int& compares) {
    int n1 = middle - left + 1;
    int n2 = right - middle;
    double* first = new double[n1];
    double* second = new double[n2];
    for (int i = 0; i < n1; i++) first[i] = a[left + i];
    for (int i = 0; i < n2; i++) second[i] = a[middle + 1 + i];

    int i = 0, j = 0, k = left;
    while (i < n1 && j < n2) {
        compares++;
        if (first[i] <= second[j]) a[k++] = first[i++];
        else a[k++] = second[j++];
    }
    while (i < n1) a[k++] = first[i++];
    while (j < n2) a[k++] = second[j++];
    delete[] first;
    delete[] second;
}

inline void mergeSortPart(double* a, int left, int right, int& compares) {
    if (left >= right) return;
    int middle = left + (right - left) / 2;
    mergeSortPart(a, left, middle, compares);
    mergeSortPart(a, middle + 1, right, compares);
    mergeParts(a, left, middle, right, compares);
}

// Splits the array in half, sorts both halves and merges them.
inline int mergeSort(double* a, int n) {
    int compares = 0;
    mergeSortPart(a, 0, n - 1, compares);
    return compares;
}

// Puts the pivot (the middle value) in its final place. Smaller values go to
// the left of it, larger values to the right.
inline int partition(double* a, int low, int high, int& compares) {
    int middle = low + (high - low) / 2;
    swapValues(a[middle], a[high]);
    double pivot = a[high];
    int smaller = low - 1;
    for (int j = low; j < high; j++) {
        compares++;
        if (a[j] <= pivot) {
            smaller++;
            swapValues(a[smaller], a[j]);
        }
    }
    swapValues(a[smaller + 1], a[high]);
    return smaller + 1;
}

inline void quickSortPart(double* a, int low, int high, int& compares) {
    if (low >= high) return;
    int pivotIndex = partition(a, low, high, compares);
    quickSortPart(a, low, pivotIndex - 1, compares);
    quickSortPart(a, pivotIndex + 1, high, compares);
}

// Sorts the part left of the pivot and the part right of it.
inline int quickSort(double* a, int n) {
    int compares = 0;
    quickSortPart(a, 0, n - 1, compares);
    return compares;
}
