// Statistics.cpp
// The calculations behind Statistics.h.
#include "Statistics.h"
#include "Sorting.h"
#include <cmath>

// Reads a percentile from a sorted array. 0.50 gives the median, 0.25 the first quartile.
static double percentileOf(const double* sorted, int n, double p) {
    double position = p * (n - 1);
    int lower = (int)position;
    double fraction = position - lower;
    if (lower + 1 >= n) return sorted[n - 1];
    return sorted[lower] + fraction * (sorted[lower + 1] - sorted[lower]);
}

ColumnStats calculateStats(const DynamicArray<double>& values) {
    ColumnStats s;
    s.count = values.getSize();
    s.min = s.max = s.mean = s.median = s.stdDev = 0;
    s.q1 = s.q3 = s.mode = 0;
    s.modeCount = 0;
    if (s.count == 0) return s;

    // A sorted copy makes the middle values easy to read.
    double* sorted = new double[s.count];
    for (int i = 0; i < s.count; i++) sorted[i] = values[i];
    mergeSort(sorted, s.count);

    s.min = sorted[0];
    s.max = sorted[s.count - 1];
    s.median = percentileOf(sorted, s.count, 0.50);
    s.q1 = percentileOf(sorted, s.count, 0.25);
    s.q3 = percentileOf(sorted, s.count, 0.75);

    double sum = 0;
    for (int i = 0; i < s.count; i++) sum += values[i];
    s.mean = sum / s.count;

    double squares = 0;
    for (int i = 0; i < s.count; i++)
        squares += (values[i] - s.mean) * (values[i] - s.mean);
    s.stdDev = sqrt(squares / s.count);

    // The mode is the value that occurs most often. In the sorted copy equal
    // values stand next to each other, so they can be counted in runs.
    int run = 1;
    for (int i = 1; i <= s.count; i++) {
        if (i < s.count && sorted[i] == sorted[i - 1]) {
            run++;
            continue;
        }
        if (run > s.modeCount) {
            s.modeCount = run;
            s.mode = sorted[i - 1];
        }
        run = 1;
    }

    delete[] sorted;
    return s;
}
