// Session.cpp
// The code behind Session.h.
#include "Session.h"
#include "Utils.h"
#include "../Algorithms/Correlation.h"
#include "../Algorithms/TopK.h"
#include "../Data/CSVReader.h"
#include "../FileSystem/CSVWriter.h"
#include "../FileSystem/ProjectFile.h"
#include "../FileSystem/ReportGenerator.h"

void Session::pairedValues(int columnX, int columnY,
                           DynamicArray<double>& x, DynamicArray<double>& y) const {
    x.clear();
    y.clear();
    for (int r = 0; r < data.rowCount(); r++) {
        double vx = 0, vy = 0;
        if (toDouble(data.column(columnX).cells[r], vx) && toDouble(data.column(columnY).cells[r], vy)) {
            x.pushBack(vx);
            y.pushBack(vy);
        }
    }
}

void Session::analyze() {
    validation = validateDataset(data);
    numericColumns = data.numericColumns();

    stats.clear();
    for (int i = 0; i < numericColumns.getSize(); i++)
        stats.pushBack(calculateStats(data.numericValues(numericColumns[i])));

    correlation.clear();
    for (int i = 0; i < numericColumns.getSize(); i++)
        for (int j = 0; j < numericColumns.getSize(); j++) {
            DynamicArray<double> x, y;
            pairedValues(numericColumns[i], numericColumns[j], x, y);
            correlation.pushBack(pearson(x, y));
        }
}

// ---- files -------------------------------------------------------------------

bool Session::loadCSV(const std::string& path, std::string& error) {
    Dataset fresh;
    if (!::loadCSV(path, fresh, error)) return false;
    data = fresh;
    undoManager.clear();
    history.clear();
    index.clear();
    loaded = true;
    analyze();
    history.add("Load file", data.getName());
    return true;
}

bool Session::loadProject(const std::string& path, std::string& error) {
    Dataset freshData;
    HistoryLog freshHistory;
    if (!::loadProject(freshData, freshHistory, path, error)) return false;
    data = freshData;
    history.clear();
    DynamicArray<HistoryEntry> entries = freshHistory.getAll();
    for (int i = 0; i < entries.getSize(); i++) history.addEntry(entries[i]);
    undoManager.clear();
    index.clear();
    loaded = true;
    analyze();
    history.add("Load project", baseName(path));
    return true;
}

bool Session::exportCSV(const std::string& path, std::string& error) {
    return saveCSV(data, path, error);
}

bool Session::saveProject(const std::string& path, std::string& error) {
    return ::saveProject(data, history, path, error);
}

// ---- cleaning ----------------------------------------------------------------

int Session::trimSpaces() {
    undoManager.saveState(data);
    int changed = trimWhitespace(data);
    analyze();
    history.add("Trim spaces", std::to_string(changed) + " cell(s)");
    return changed;
}

int Session::removeDuplicates() {
    undoManager.saveState(data);
    int removed = removeDuplicateRows(data);
    analyze();
    history.add("Remove duplicates", std::to_string(removed) + " row(s)");
    return removed;
}

int Session::removeRowsWithMissing() {
    undoManager.saveState(data);
    int removed = dropRowsWithMissing(data);
    analyze();
    history.add("Remove rows with missing values", std::to_string(removed) + " row(s)");
    return removed;
}

int Session::fillMissing(int columnIndex, FillStrategy strategy) {
    undoManager.saveState(data);
    int filled = fillMissingColumn(data, columnIndex, strategy);
    analyze();
    history.add("Fill missing values", data.column(columnIndex).name + ": " +
                std::to_string(filled) + " cell(s)");
    return filled;
}

int Session::fillMissingAll(FillStrategy strategy) {
    undoManager.saveState(data);
    int filled = fillMissingAllColumns(data, strategy);
    analyze();
    history.add("Fill missing values", std::to_string(filled) + " cell(s)");
    return filled;
}

int Session::fixInvalid(int columnIndex, FillStrategy strategy) {
    undoManager.saveState(data);
    int fixed = fixInvalidColumn(data, columnIndex, strategy);
    analyze();
    history.add("Correct invalid values", data.column(columnIndex).name + ": " +
                std::to_string(fixed) + " cell(s)");
    return fixed;
}

int Session::fixInvalidAll(FillStrategy strategy) {
    undoManager.saveState(data);
    int fixed = fixInvalidAllColumns(data, strategy);
    analyze();
    history.add("Correct invalid values", std::to_string(fixed) + " cell(s)");
    return fixed;
}

bool Session::undo() {
    if (!undoManager.undo(data)) return false;
    analyze();
    history.add("Undo", "");
    return true;
}

bool Session::redo() {
    if (!undoManager.redo(data)) return false;
    analyze();
    history.add("Redo", "");
    return true;
}

// ---- analysis ----------------------------------------------------------------

double Session::correlationOf(int first, int second) const {
    int n = numericColumns.getSize();
    return correlation[first * n + second];
}

double Session::strongestPair(int& first, int& second) const {
    first = 0;
    second = 0;
    double best = 0;
    double bestStrength = 0;
    for (int i = 0; i < numericColumns.getSize(); i++)
        for (int j = i + 1; j < numericColumns.getSize(); j++) {
            double r = correlationOf(i, j);
            double strength = r < 0 ? -r : r;
            if (strength > bestStrength) {
                bestStrength = strength;
                best = r;
                first = i;
                second = j;
            }
        }
    return best;
}

void Session::topK(int columnIndex, int k, bool largest, DynamicArray<int>& rows) const {
    DynamicArray<RowValue> items;
    for (int r = 0; r < data.rowCount(); r++) {
        double value = 0;
        if (toDouble(data.column(columnIndex).cells[r], value)) {
            RowValue item;
            item.value = value;
            item.row = r;
            items.pushBack(item);
        }
    }
    ::topK(items, k, largest, rows);
}

// ---- index -------------------------------------------------------------------

void Session::buildIndex(int columnIndex) {
    index.build(data, columnIndex);
    history.add("Build index", data.column(columnIndex).name);
}

bool Session::searchIndex(double key, int& row, int& compares) const {
    return index.search(key, row, compares);
}

void Session::rangeQuery(double low, double high, DynamicArray<int>& rows) const {
    index.rangeQuery(low, high, rows);
}

// ---- output ------------------------------------------------------------------

std::string Session::buildReport(int topKColumn, int k, const std::string& extraText) const {
    return ReportGenerator::build(*this, topKColumn, k, extraText);
}
