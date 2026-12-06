// CSVReader.h
// Reads CSV text into a Dataset.
#pragma once
#include <istream>
#include <string>
#include "Dataset.h"

// Splits one line into cells. Text inside quotes stays together.
DynamicArray<std::string> splitLine(const std::string& line, char delimiter);

// Finds the delimiter of a file: comma, semicolon or tab.
char detectDelimiter(const std::string& headerLine);

// Reads the header line and all rows from a stream.
bool readCSV(std::istream& in, Dataset& data);

// Opens a file and reads it. Returns false and an error text when it fails.
bool loadCSV(const std::string& path, Dataset& data, std::string& error);
