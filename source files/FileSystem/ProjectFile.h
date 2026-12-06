// ProjectFile.h
// Saves and loads a session as a simple text file (.sda).
//
// The file looks like this:
//
//      PRISM-SDA 1.0
//      name=weather_messy.csv
//      originalRows=383
//      [history]
//      2026-12-03 14:05:22|Trim spaces|33 cell(s)
//      [/history]
//      [data]
//      Date,Temperature_C,Humidity_Pct
//      2026-01-01,20.3,75
//      [/data]
#pragma once
#include <string>
#include "../Data/Dataset.h"
#include "../Data/HistoryLog.h"

// Writes the dataset and the history into a file.
bool saveProject(const Dataset& data, const HistoryLog& history,
                 const std::string& path, std::string& error);

// Reads them back.
bool loadProject(Dataset& data, HistoryLog& history,
                 const std::string& path, std::string& error);
