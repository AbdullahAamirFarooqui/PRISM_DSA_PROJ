// Statistics.h
// Descriptive statistics of a list of numbers.
#pragma once
#include "../DSA/DynamicArray.h"

struct ColumnStats {
    int count;
    double min;
    double max;
    double mean;
    double median;
    double stdDev;
    double q1;
    double q3;
    double mode;
    int modeCount;
};

// Calculates every measure of the list. The list itself is not changed.
ColumnStats calculateStats(const DynamicArray<double>& values);
