// DataValidator.cpp
// The code behind DataValidator.h.
#include "DataValidator.h"
#include "../DSA/HashTable.h"

ValidationReport validateDataset(const Dataset& data) {
    ValidationReport report;
    report.rows = data.rowCount();
    report.columns = data.columnCount();
    report.totalMissing = 0;
    report.totalInvalid = 0;
    report.duplicateRows = 0;
    report.completeness = 0;

    // Look at every column: count missing cells, invalid cells and distinct values.
    for (int c = 0; c < data.columnCount(); c++) {
        int missing = 0, invalid = 0;
        HashTable seen;
        for (int r = 0; r < data.rowCount(); r++) {
            if (data.isMissing(c, r)) {
                missing++;
                continue;
            }
            if (data.isInvalid(c, r)) invalid++;
            else seen.getOrInsert(data.column(c).cells[r])++;
        }
        report.missingPerColumn.pushBack(missing);
        report.invalidPerColumn.pushBack(invalid);
        report.distinctPerColumn.pushBack(seen.getSize());
        report.totalMissing += missing;
        report.totalInvalid += invalid;
    }

    // Two rows are duplicates when their cells hold the same texts.
    HashTable rowSeen;
    for (int r = 0; r < data.rowCount(); r++) {
        int& count = rowSeen.getOrInsert(data.rowSignature(r));
        count++;
        if (count > 1) {
            report.duplicateRows++;
            report.duplicateRowsList.pushBack(r);
        }
    }

    int cells = report.rows * report.columns;
    if (cells > 0)
        report.completeness = 100.0 * (cells - report.totalMissing - report.totalInvalid) / cells;
    return report;
}
