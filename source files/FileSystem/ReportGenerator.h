// ReportGenerator.h
// Builds the text report of a session.
#pragma once
#include <string>
#include "../Core/Session.h"

class ReportGenerator {
public:
    // The whole report as text. extraText is added at the end.
    static std::string build(const Session& session, int topKColumn, int k,
                             const std::string& extraText);

    // Writes a text into a file. Returns false and an error text when it fails.
    static bool save(const std::string& text, const std::string& path, std::string& error);
};
