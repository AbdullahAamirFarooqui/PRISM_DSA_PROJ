// DataCleaner.h
// The cleaning operations. Every function returns how many cells or rows it changed.
#pragma once
#include "Dataset.h"

// How an empty or invalid cell is replaced.
enum FillStrategy { FILL_MEAN, FILL_MEDIAN, FILL_ZERO };

// Removes the spaces at the start and at the end of every cell.
int trimWhitespace(Dataset& data);

// Removes the repeated rows and keeps the first copy of each.
int removeDuplicateRows(Dataset& data);

// Removes the rows that have at least one empty cell.
int dropRowsWithMissing(Dataset& data);

// Replaces the empty cells of one column. A numeric column gets the mean, the
// median or 0; a text column gets its most common text.
int fillMissingColumn(Dataset& data, int columnIndex, FillStrategy strategy);

// Does the same for every column.
int fillMissingAllColumns(Dataset& data, FillStrategy strategy);

// Replaces the cells of one numeric column that are not numbers.
int fixInvalidColumn(Dataset& data, int columnIndex, FillStrategy strategy);

// Does the same for every numeric column.
int fixInvalidAllColumns(Dataset& data, FillStrategy strategy);

// The value that is used to fill a column: its mean, its median or 0.
double fillValue(const Dataset& data, int columnIndex, FillStrategy strategy);
