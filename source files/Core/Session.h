// Session.h
// The Session holds the loaded dataset and everything that was calculated from
// it. The console application only calls the methods of this class.
#pragma once
#include <string>
#include "../Data/Dataset.h"
#include "../Data/DataValidator.h"
#include "../Data/DataCleaner.h"
#include "../Data/UndoManager.h"
#include "../Data/HistoryLog.h"
#include "../Data/IndexEngine.h"
#include "../Algorithms/Statistics.h"

class Session {
    Dataset data;
    ValidationReport validation;
    DynamicArray<int> numericColumns;   // the positions of the numeric columns
    DynamicArray<ColumnStats> stats;    // one entry for every numeric column
    DynamicArray<double> correlation;   // the correlation of every pair, row by row
    ColumnIndex index;
    HistoryLog history;
    UndoManager undoManager;
    bool loaded;

    // Collects the rows where both columns hold a number.
    void pairedValues(int columnX, int columnY,
                      DynamicArray<double>& x, DynamicArray<double>& y) const;

public:
    Session() : loaded(false) {}

    bool isLoaded() const { return loaded; }
    const Dataset& dataset() const { return data; }
    const ValidationReport& report() const { return validation; }
    const DynamicArray<int>& getNumericColumns() const { return numericColumns; }
    const DynamicArray<ColumnStats>& getStats() const { return stats; }
    const ColumnIndex& getIndex() const { return index; }
    const HistoryLog& getHistory() const { return history; }
    int getUndoDepth() const { return undoManager.getUndoDepth(); }
    int getRedoDepth() const { return undoManager.getRedoDepth(); }

    // Calculates the quality report, the statistics and the correlations again.
    void analyze();

    // ---- files ----
    bool loadCSV(const std::string& path, std::string& error);
    bool loadProject(const std::string& path, std::string& error);
    bool exportCSV(const std::string& path, std::string& error);
    bool saveProject(const std::string& path, std::string& error);

    // ---- cleaning (every step can be undone) ----
    int trimSpaces();
    int removeDuplicates();
    int removeRowsWithMissing();
    int fillMissing(int columnIndex, FillStrategy strategy);
    int fillMissingAll(FillStrategy strategy);
    int fixInvalid(int columnIndex, FillStrategy strategy);
    int fixInvalidAll(FillStrategy strategy);
    bool undo();
    bool redo();

    // ---- analysis ----
    // The correlation of two numeric columns. The numbers are the positions
    // of the columns in getNumericColumns().
    double correlationOf(int first, int second) const;

    // Finds the pair with the largest correlation and returns its value.
    double strongestPair(int& first, int& second) const;

    // Writes the rows of the K largest or smallest values, best one first.
    void topK(int columnIndex, int k, bool largest, DynamicArray<int>& rows) const;

    // ---- index ----
    void buildIndex(int columnIndex);
    bool searchIndex(double key, int& row, int& compares) const;
    void rangeQuery(double low, double high, DynamicArray<int>& rows) const;

    // ---- output ----
    // The text report. extraText is added at the end (used for the benchmarks).
    std::string buildReport(int topKColumn, int k, const std::string& extraText) const;
};
