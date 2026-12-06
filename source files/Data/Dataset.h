// Dataset.h
// The data model: a table with a name and a list of columns.
#pragma once
#include <string>
#include "../DSA/DynamicArray.h"

struct Column {
    std::string name;
    bool isNumeric;
    DynamicArray<std::string> cells;   // the text of every cell
};

class Dataset {
    std::string name;
    std::string sourcePath;
    DynamicArray<Column> columns;
    int originalRows;

public:
    Dataset() : originalRows(0) {}

    std::string getName() const { return name; }
    void setName(const std::string& n) { name = n; }

    std::string getSourcePath() const { return sourcePath; }
    void setSourcePath(const std::string& p) { sourcePath = p; }

    // The number of rows when the file was loaded.
    int getOriginalRows() const { return originalRows; }
    void setOriginalRows(int n) { originalRows = n; }

    int columnCount() const { return columns.getSize(); }
    int rowCount() const { return columns.isEmpty() ? 0 : columns[0].cells.getSize(); }

    void addColumn(const std::string& columnName, bool numeric) {
        Column c;
        c.name = columnName;
        c.isNumeric = numeric;
        columns.pushBack(c);
    }

    Column& column(int index) { return columns[index]; }
    const Column& column(int index) const { return columns[index]; }

    // The position of a column name, or -1 when there is no such column.
    int indexOfColumn(const std::string& columnName) const;

    // Adds one row. Columns that the row does not reach get an empty cell.
    void addRow(const DynamicArray<std::string>& cells);

    // Removes one row from every column.
    void removeRow(int row);

    void clear();

    // For example "weather_messy.csv (383 rows x 7 columns)".
    std::string describe() const;

    // True when the cell is empty or contains only spaces.
    bool isMissing(int columnIndex, int row) const;

    // True when a numeric column holds a text that is not a number.
    bool isInvalid(int columnIndex, int row) const;

    // The numbers of a numeric column. Missing and invalid cells are skipped.
    DynamicArray<double> numericValues(int columnIndex) const;

    // The whole row as one text. Two rows with the same text are duplicates.
    std::string rowSignature(int row) const;

    // The positions of the numeric columns.
    DynamicArray<int> numericColumns() const;
};
