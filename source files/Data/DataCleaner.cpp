// DataCleaner.cpp
// The code behind DataCleaner.h.
#include "DataCleaner.h"
#include "../Algorithms/Statistics.h"
#include "../Core/Utils.h"
#include "../DSA/HashTable.h"

int trimWhitespace(Dataset& data) {
    int changed = 0;
    for (int c = 0; c < data.columnCount(); c++)
        for (int r = 0; r < data.rowCount(); r++) {
            std::string& cell = data.column(c).cells[r];
            std::string cleaned = trim(cell);
            if (cleaned != cell) {
                cell = cleaned;
                changed++;
            }
        }
    return changed;
}

int removeDuplicateRows(Dataset& data) {
    // First find the repeated rows, then remove them from the end so that the
    // row numbers of the rows that are still to be removed do not change.
    HashTable seen;
    DynamicArray<int> repeated;
    for (int r = 0; r < data.rowCount(); r++) {
        int& count = seen.getOrInsert(data.rowSignature(r));
        count++;
        if (count > 1) repeated.pushBack(r);
    }
    for (int i = repeated.getSize() - 1; i >= 0; i--) data.removeRow(repeated[i]);
    return repeated.getSize();
}

int dropRowsWithMissing(Dataset& data) {
    int removed = 0;
    for (int r = data.rowCount() - 1; r >= 0; r--) {
        bool hasMissing = false;
        for (int c = 0; c < data.columnCount(); c++)
            if (data.isMissing(c, r)) hasMissing = true;
        if (hasMissing) {
            data.removeRow(r);
            removed++;
        }
    }
    return removed;
}

double fillValue(const Dataset& data, int columnIndex, FillStrategy strategy) {
    if (strategy == FILL_ZERO) return 0;
    DynamicArray<double> values = data.numericValues(columnIndex);
    if (values.getSize() == 0) return 0;
    ColumnStats stats = calculateStats(values);
    return strategy == FILL_MEAN ? stats.mean : stats.median;
}

// The text that occurs most often in a column.
std::string mostCommonText(const Dataset& data, int columnIndex) {
    HashTable counts;
    std::string best = "";
    int bestCount = 0;
    for (int r = 0; r < data.rowCount(); r++) {
        if (data.isMissing(columnIndex, r)) continue;
        int& count = counts.getOrInsert(data.column(columnIndex).cells[r]);
        count++;
        if (count > bestCount) {
            bestCount = count;
            best = data.column(columnIndex).cells[r];
        }
    }
    return best;
}

int fillMissingColumn(Dataset& data, int columnIndex, FillStrategy strategy) {
    std::string replacement = data.column(columnIndex).isNumeric
        ? toString(fillValue(data, columnIndex, strategy))
        : mostCommonText(data, columnIndex);
    int filled = 0;
    for (int r = 0; r < data.rowCount(); r++)
        if (data.isMissing(columnIndex, r)) {
            data.column(columnIndex).cells[r] = replacement;
            filled++;
        }
    return filled;
}

int fillMissingAllColumns(Dataset& data, FillStrategy strategy) {
    int filled = 0;
    for (int c = 0; c < data.columnCount(); c++)
        filled += fillMissingColumn(data, c, strategy);
    return filled;
}

int fixInvalidColumn(Dataset& data, int columnIndex, FillStrategy strategy) {
    if (!data.column(columnIndex).isNumeric) return 0;
    std::string replacement = toString(fillValue(data, columnIndex, strategy));
    int fixed = 0;
    for (int r = 0; r < data.rowCount(); r++)
        if (data.isInvalid(columnIndex, r)) {
            data.column(columnIndex).cells[r] = replacement;
            fixed++;
        }
    return fixed;
}

int fixInvalidAllColumns(Dataset& data, FillStrategy strategy) {
    int fixed = 0;
    DynamicArray<int> numeric = data.numericColumns();
    for (int i = 0; i < numeric.getSize(); i++)
        fixed += fixInvalidColumn(data, numeric[i], strategy);
    return fixed;
}
