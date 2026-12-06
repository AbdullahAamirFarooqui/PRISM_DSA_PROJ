// ProjectFile.cpp
// The code behind ProjectFile.h.
#include "ProjectFile.h"
#include "CSVWriter.h"
#include "../Data/CSVReader.h"
#include "../Core/Utils.h"
#include <cstdlib>
#include <fstream>
#include <sstream>

bool saveProject(const Dataset& data, const HistoryLog& history,
                 const std::string& path, std::string& error) {
    std::ofstream file(path.c_str());
    if (!file) {
        error = "Cannot write the file: " + path;
        return false;
    }

    file << "PRISM-SDA 1.0\n";
    file << "name=" << data.getName() << "\n";
    file << "originalRows=" << data.getOriginalRows() << "\n";

    file << "[history]\n";
    DynamicArray<HistoryEntry> entries = history.getAll();
    for (int i = 0; i < entries.getSize(); i++)
        file << entries[i].time << "|" << entries[i].action << "|" << entries[i].detail << "\n";
    file << "[/history]\n";

    file << "[data]\n" << datasetToCSV(data) << "[/data]\n";
    file.close();
    return true;
}

bool loadProject(Dataset& data, HistoryLog& history,
                 const std::string& path, std::string& error) {
    std::ifstream file(path.c_str());
    if (!file) {
        error = "Cannot open the file: " + path;
        return false;
    }

    std::string line;
    if (!std::getline(file, line) || trim(line) != "PRISM-SDA 1.0") {
        error = "This is not a PRISM project file: " + path;
        return false;
    }

    std::string name = "";
    int originalRows = 0;
    std::string historyText = "";
    std::string dataText = "";
    std::string section = "header";

    while (std::getline(file, line)) {
        std::string text = trim(line);
        if (section == "header") {
            if (text == "[history]") section = "history";
            else if (text.rfind("name=", 0) == 0) name = text.substr(5);
            else if (text.rfind("originalRows=", 0) == 0) originalRows = atoi(text.substr(13).c_str());
        } else if (section == "history") {
            if (text == "[/history]") section = "afterHistory";
            else historyText += text + "\n";
        } else if (section == "afterHistory") {
            if (text == "[data]") section = "data";
        } else if (section == "data") {
            if (text == "[/data]") break;
            dataText += line + "\n";
        }
    }
    file.close();

    // Read the saved rows with the normal CSV reader.
    std::istringstream dataStream(dataText);
    if (!readCSV(dataStream, data)) {
        error = "The project file has no data: " + path;
        return false;
    }
    data.setName(name);
    data.setSourcePath(path);
    data.setOriginalRows(originalRows);

    // Read the history lines: time | action | detail
    history.clear();
    std::istringstream historyStream(historyText);
    while (std::getline(historyStream, line)) {
        size_t first = line.find('|');
        size_t second = line.find('|', first + 1);
        if (first == std::string::npos || second == std::string::npos) continue;
        HistoryEntry entry;
        entry.time = line.substr(0, first);
        entry.action = line.substr(first + 1, second - first - 1);
        entry.detail = line.substr(second + 1);
        history.addEntry(entry);
    }
    return true;
}
