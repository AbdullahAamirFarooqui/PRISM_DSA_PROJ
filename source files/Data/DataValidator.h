// DataValidator.h
// Checks the quality of a dataset.
#pragma once
#include "Dataset.h"

struct ValidationReport {
    int rows;
    int columns;
    int totalMissing;      // cells that are empty
    int totalInvalid;      // cells of a numeric column that are not numbers
    int duplicateRows;     // rows that repeat an earlier row
    double completeness;   // percent of cells that hold a usable value

    DynamicArray<int> missingPerColumn;
    DynamicArray<int> invalidPerColumn;
    DynamicArray<int> distinctPerColumn;
    DynamicArray<int> duplicateRowsList;   // the row numbers of the repeated rows
};

// Counts the problems in the dataset.
ValidationReport validateDataset(const Dataset& data);
