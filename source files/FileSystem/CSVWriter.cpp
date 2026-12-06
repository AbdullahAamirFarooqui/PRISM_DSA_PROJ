// CSVWriter.cpp
// The code behind CSVWriter.h.
#include "CSVWriter.h"
#include <fstream>

std::string csvCell(const std::string& text) {
    bool needsQuotes = text.find(',') != std::string::npos ||
                       text.find('"') != std::string::npos ||
                       text.find('\n') != std::string::npos;
    if (!needsQuotes) return text;

    std::string out = "\"";
    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] == '"') out += '"';   // a quote inside a quoted cell is doubled
        out += text[i];
    }
    out += "\"";
    return out;
}

std::string datasetToCSV(const Dataset& data) {
    std::string text = "";
    for (int c = 0; c < data.columnCount(); c++) {
        if (c > 0) text += ",";
        text += csvCell(data.column(c).name);
    }
    text += "\n";

    for (int r = 0; r < data.rowCount(); r++) {
        for (int c = 0; c < data.columnCount(); c++) {
            if (c > 0) text += ",";
            text += csvCell(data.column(c).cells[r]);
        }
        text += "\n";
    }
    return text;
}

bool saveCSV(const Dataset& data, const std::string& path, std::string& error) {
    std::ofstream file(path.c_str());
    if (!file) {
        error = "Cannot write the file: " + path;
        return false;
    }
    file << datasetToCSV(data);
    file.close();
    return true;
}
