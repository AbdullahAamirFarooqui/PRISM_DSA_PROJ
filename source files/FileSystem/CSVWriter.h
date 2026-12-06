// CSVWriter.h
// Writes a Dataset as CSV text.
#pragma once
#include <string>
#include "../Data/Dataset.h"

// One cell as CSV text. It gets quotes when it contains a comma, a quote or a new line.
std::string csvCell(const std::string& text);

// The whole dataset as CSV text.
std::string datasetToCSV(const Dataset& data);

// Writes the dataset into a file. Returns false and an error text when it fails.
bool saveCSV(const Dataset& data, const std::string& path, std::string& error);
