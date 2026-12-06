// Utils.h
// Small helper functions that are used all over the program.
#pragma once
#include <string>

// Removes the spaces at the start and at the end of a text.
std::string trim(const std::string& text);

// Reads a number from a text. Returns false when the text is not a number.
bool toDouble(const std::string& text, double& value);

// True when the text is a number.
bool isNumber(const std::string& text);

// A number as text with the given number of decimals.
std::string toString(double value, int decimals = 2);

// The current date and time, for example "2026-12-03 14:05:22".
std::string currentTime();

// The time in milliseconds. Two calls give the time that passed between them.
double nowMs();

// The file name without the folders.
std::string baseName(const std::string& path);
