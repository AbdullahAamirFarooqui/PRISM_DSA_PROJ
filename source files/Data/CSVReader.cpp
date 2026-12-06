// CSVReader.cpp
// The code behind CSVReader.h.
#include "CSVReader.h"
#include "../Core/Utils.h"
#include <fstream>

DynamicArray<std::string> splitLine(const std::string& line, char delimiter) {
    DynamicArray<std::string> parts;
    std::string current = "";
    bool insideQuotes = false;

    for (size_t i = 0; i < line.size(); i++) {
        char c = line[i];
        if (c == '"') {
            insideQuotes = !insideQuotes;
        } else if (c == delimiter && !insideQuotes) {
            parts.pushBack(current);
            current = "";
        } else {
            current += c;
        }
    }
    parts.pushBack(current);
    return parts;
}

char detectDelimiter(const std::string& headerLine) {
    int commas = 0, semicolons = 0, tabs = 0;
    for (size_t i = 0; i < headerLine.size(); i++) {
        if (headerLine[i] == ',') commas++;
        if (headerLine[i] == ';') semicolons++;
        if (headerLine[i] == '\t') tabs++;
    }
    if (semicolons > commas && semicolons >= tabs) return ';';
    if (tabs > commas && tabs > semicolons) return '\t';
    return ',';
}

bool readCSV(std::istream& in, Dataset& data) {
    data.clear();

    std::string headerLine;
    if (!std::getline(in, headerLine)) return false;   // the file is empty
    char delimiter = detectDelimiter(headerLine);

    // The first line holds the column names.
    DynamicArray<std::string> names = splitLine(headerLine, delimiter);
    for (int i = 0; i < names.getSize(); i++) {
        std::string name = trim(names[i]);
        if (name.empty()) name = "Column" + std::to_string(i + 1);
        data.addColumn(name, false);
    }

    // Every following line is one row. Empty lines and comment lines are skipped.
    std::string line;
    while (std::getline(in, line)) {
        std::string stripped = trim(line);
        if (stripped.empty() || stripped[0] == '#') continue;
        data.addRow(splitLine(line, delimiter));
    }

    // A column is numeric when at least 80 percent of its filled cells are
    // numbers. The remaining cells are the invalid ones.
    for (int c = 0; c < data.columnCount(); c++) {
        int filled = 0, numbers = 0;
        for (int r = 0; r < data.rowCount(); r++) {
            if (data.isMissing(c, r)) continue;
            filled++;
            if (isNumber(data.column(c).cells[r])) numbers++;
        }
        data.column(c).isNumeric = filled > 0 && numbers * 100 >= filled * 80;
    }
    return true;
}

bool loadCSV(const std::string& path, Dataset& data, std::string& error) {
    std::ifstream file(path.c_str());
    if (!file) {
        error = "Cannot open the file: " + path;
        return false;
    }
    if (!readCSV(file, data)) {
        error = "The file is empty: " + path;
        return false;
    }
    file.close();

    data.setName(baseName(path));
    data.setSourcePath(path);
    data.setOriginalRows(data.rowCount());
    return true;
}
