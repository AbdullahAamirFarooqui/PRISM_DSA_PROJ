// Searching.h
// Two ways to look for a value in an array.
#pragma once

// Walks through the array from the start. Returns the position, or -1.
inline int linearSearch(const double* a, int n, double key, int& compares) {
    for (int i = 0; i < n; i++) {
        compares++;
        if (a[i] == key) return i;
    }
    return -1;
}

// Looks at the middle of a sorted array again and again. Returns the position, or -1.
inline int binarySearch(const double* a, int n, double key, int& compares) {
    int low = 0;
    int high = n - 1;
    while (low <= high) {
        int middle = low + (high - low) / 2;
        compares++;
        if (a[middle] == key) return middle;
        if (a[middle] < key) low = middle + 1;
        else high = middle - 1;
    }
    return -1;
}
