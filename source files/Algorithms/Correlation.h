// Correlation.h
// The Pearson correlation between two lists of numbers.
#pragma once
#include <cmath>
#include "../DSA/DynamicArray.h"

// Returns a number between -1 and 1. Both lists must have the same length.
// A value near 1 means the two lists rise together, near -1 that one rises
// while the other falls, and near 0 that there is no straight-line relation.
inline double pearson(const DynamicArray<double>& x, const DynamicArray<double>& y) {
    int n = x.getSize();
    if (n == 0 || y.getSize() != n) return 0;

    double sumX = 0, sumY = 0, sumXY = 0, sumX2 = 0, sumY2 = 0;
    for (int i = 0; i < n; i++) {
        sumX += x[i];
        sumY += y[i];
        sumXY += x[i] * y[i];
        sumX2 += x[i] * x[i];
        sumY2 += y[i] * y[i];
    }

    double top = n * sumXY - sumX * sumY;
    double bottom = sqrt((n * sumX2 - sumX * sumX) * (n * sumY2 - sumY * sumY));
    if (bottom == 0) return 0;
    return top / bottom;
}
