// test_algorithms.cpp
// Tests of the sorting, searching and statistics functions.
#include "TestFramework.h"
#include "../src/Algorithms/Sorting.h"
#include "../src/Algorithms/Searching.h"
#include "../src/Algorithms/Statistics.h"
#include "../src/Algorithms/Correlation.h"
#include "../src/Algorithms/TopK.h"
#include "../src/Core/Utils.h"

static bool isSorted(const double* a, int n) {
    for (int i = 1; i < n; i++)
        if (a[i - 1] > a[i]) return false;
    return true;
}

// Sorts the array with one of the five algorithms.
static int sortWith(int which, double* a, int n) {
    if (which == 0) return bubbleSort(a, n);
    if (which == 1) return selectionSort(a, n);
    if (which == 2) return insertionSort(a, n);
    if (which == 3) return mergeSort(a, n);
    return quickSort(a, n);
}

TEST(Sorting_AllAlgorithmsSort) {
    double original[8] = {5, 3, 9, 1, 7, 3, 0, -2};
    for (int which = 0; which < 5; which++) {
        double a[8];
        for (int i = 0; i < 8; i++) a[i] = original[i];
        int compares = sortWith(which, a, 8);
        CHECK(isSorted(a, 8));
        CHECK(a[0] == -2);
        CHECK(a[7] == 9);
        CHECK(compares > 0);
    }
}

TEST(Sorting_SortedReverseAndSmall) {
    double sorted[5] = {1, 2, 3, 4, 5};
    double reverse[5] = {5, 4, 3, 2, 1};
    for (int which = 0; which < 5; which++) {
        sortWith(which, sorted, 5);
        sortWith(which, reverse, 5);
        CHECK(isSorted(sorted, 5));
        CHECK(isSorted(reverse, 5));
        CHECK_EQ(sortWith(which, sorted, 0), 0);    // an empty array is fine
        CHECK_EQ(sortWith(which, sorted, 1), 0);    // one value needs no comparison
    }
}

TEST(Searching_FindsTheKey) {
    double a[6] = {1, 3, 5, 7, 9, 11};
    int linear = 0, binary = 0;
    CHECK_EQ(linearSearch(a, 6, 7, linear), 3);
    CHECK_EQ(binarySearch(a, 6, 7, binary), 3);
    CHECK(binary < linear);                        // binary search is faster here
    CHECK_EQ(linearSearch(a, 6, 4, linear), -1);
    CHECK_EQ(binarySearch(a, 6, 4, binary), -1);
    CHECK_EQ(binarySearch(a, 6, 1, binary), 0);
    CHECK_EQ(binarySearch(a, 6, 11, binary), 5);
}

TEST(Statistics_BasicMeasures) {
    DynamicArray<double> values;
    for (int i = 1; i <= 5; i++) values.pushBack(i);    // 1 2 3 4 5
    ColumnStats s = calculateStats(values);
    CHECK_EQ(s.count, 5);
    CHECK(s.min == 1);
    CHECK(s.max == 5);
    CHECK(s.mean == 3);
    CHECK(s.median == 3);
    CHECK(s.q1 == 2);
    CHECK(s.q3 == 4);
    CHECK(s.stdDev > 1.41 && s.stdDev < 1.42);
    CHECK(s.modeCount == 1);                           // every value appears once
}

TEST(Statistics_ModeAndEmptyList) {
    DynamicArray<double> values;
    values.pushBack(2);
    values.pushBack(5);
    values.pushBack(5);
    values.pushBack(1);
    ColumnStats s = calculateStats(values);
    CHECK(s.mode == 5);
    CHECK_EQ(s.modeCount, 2);
    CHECK(s.median == 3.5);

    DynamicArray<double> none;
    ColumnStats empty = calculateStats(none);
    CHECK_EQ(empty.count, 0);
    CHECK(empty.mean == 0);
}

TEST(Correlation_PerfectAndNegative) {
    DynamicArray<double> x, y, down, other;
    for (int i = 1; i <= 5; i++) {
        x.pushBack(i);
        y.pushBack(2 * i + 1);
        down.pushBack(-i);
    }
    CHECK(pearson(x, y) > 0.9999);
    CHECK(pearson(x, down) < -0.9999);
    other.pushBack(1);
    CHECK(pearson(x, other) == 0);        // lists of different length
    CHECK(pearson(x, x) > 0.9999);
}

TEST(TopK_LargestAndSmallest) {
    DynamicArray<RowValue> items;
    double values[6] = {4, 9, 1, 7, 2, 8};
    for (int i = 0; i < 6; i++) {
        RowValue item;
        item.value = values[i];
        item.row = i;
        items.pushBack(item);
    }
    DynamicArray<int> rows;
    topK(items, 3, true, rows);
    CHECK_EQ(rows.getSize(), 3);
    CHECK_EQ(rows[0], 1);                 // 9
    CHECK_EQ(rows[1], 5);                 // 8
    CHECK_EQ(rows[2], 3);                 // 7
    topK(items, 2, false, rows);
    CHECK_EQ(rows[0], 2);                 // 1
    CHECK_EQ(rows[1], 4);                 // 2
    topK(items, 10, true, rows);          // more than the list holds
    CHECK_EQ(rows.getSize(), 6);
}

TEST(Utils_TrimNumbersAndNames) {
    CHECK(trim("  hello  ") == "hello");
    CHECK(trim("   ") == "");
    double v = 0;
    CHECK(toDouble(" 12.5 ", v));
    CHECK(v == 12.5);
    CHECK(toDouble("-3", v));
    CHECK(v == -3);
    CHECK(!toDouble("abc", v));
    CHECK(!toDouble("", v));
    CHECK(!toDouble("12..5", v));
    CHECK(!toDouble("30C", v));
    CHECK(!toDouble("N/A", v));
    CHECK(isNumber("1e3"));
    CHECK(toString(3.14159, 2) == "3.14");
    CHECK(baseName("datasets/weather_clean.csv") == "weather_clean.csv");
    CHECK(baseName("rainfall.csv") == "rainfall.csv");
}
