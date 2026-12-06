// Dataset.cpp
// The code behind Dataset.h.
#include "Dataset.h"
#include "../Core/Utils.h"

int Dataset::indexOfColumn(const std::string& columnName) const {
    for (int i = 0; i < columns.getSize(); i++)
        if (columns[i].name == columnName) return i;
    return -1;
}

void Dataset::addRow(const DynamicArray<std::string>& cells) {
    for (int c = 0; c < columns.getSize(); c++)
        columns[c].cells.pushBack(c < cells.getSize() ? cells[c] : std::string(""));
}

void Dataset::removeRow(int row) {
    for (int c = 0; c < columns.getSize(); c++) columns[c].cells.removeAt(row);
}

void Dataset::clear() {
    columns.clear();
    name = "";
    sourcePath = "";
    originalRows = 0;
}

std::string Dataset::describe() const {
    return name + " (" + std::to_string(rowCount()) + " rows x " +
           std::to_string(columnCount()) + " columns)";
}

bool Dataset::isMissing(int columnIndex, int row) const {
    return trim(columns[columnIndex].cells[row]).empty();
}

bool Dataset::isInvalid(int columnIndex, int row) const {
    if (!columns[columnIndex].isNumeric) return false;
    if (isMissing(columnIndex, row)) return false;
    return !isNumber(columns[columnIndex].cells[row]);
}

DynamicArray<double> Dataset::numericValues(int columnIndex) const {
    DynamicArray<double> values;
    if (!columns[columnIndex].isNumeric) return values;
    for (int r = 0; r < rowCount(); r++) {
        double v = 0;
        if (toDouble(columns[columnIndex].cells[r], v)) values.pushBack(v);
    }
    return values;
}

std::string Dataset::rowSignature(int row) const {
    std::string text = "";
    for (int c = 0; c < columns.getSize(); c++) {
        text += trim(columns[c].cells[row]);
        text += '\x1F';   // a separator that does not occur in normal data
    }
    return text;
}

DynamicArray<int> Dataset::numericColumns() const {
    DynamicArray<int> list;
    for (int i = 0; i < columns.getSize(); i++)
        if (columns[i].isNumeric) list.pushBack(i);
    return list;
}
