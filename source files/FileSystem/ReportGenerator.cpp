// ReportGenerator.cpp
// The code behind ReportGenerator.h.
#include "ReportGenerator.h"
#include "../Core/Utils.h"
#include <fstream>
#include <iomanip>
#include <sstream>

std::string ReportGenerator::build(const Session& session, int topKColumn, int k,
                                   const std::string& extraText) {
    const Dataset& data = session.dataset();
    const ValidationReport& quality = session.report();
    const DynamicArray<int>& numeric = session.getNumericColumns();
    std::ostringstream out;

    out << "PRISM - Scientific Data Analyzer\n";
    out << "Analysis report\n";
    out << std::string(60, '=') << "\n\n";

    out << "1. Dataset\n";
    out << "   File    : " << data.getName() << "\n";
    out << "   Rows    : " << data.rowCount() << " (loaded " << data.getOriginalRows() << ")\n";
    out << "   Columns : " << data.columnCount() << "\n\n";

    out << "2. Data quality\n";
    out << "   Missing cells  : " << quality.totalMissing << "\n";
    out << "   Invalid cells  : " << quality.totalInvalid << "\n";
    out << "   Duplicate rows : " << quality.duplicateRows << "\n";
    out << "   Completeness   : " << toString(quality.completeness) << " %\n\n";

    out << "3. Statistics of the numeric columns\n";
    for (int i = 0; i < numeric.getSize(); i++) {
        const ColumnStats& s = session.getStats()[i];
        out << "   " << data.column(numeric[i]).name << "\n";
        out << "     count " << s.count << "   min " << toString(s.min)
            << "   max " << toString(s.max) << "   mean " << toString(s.mean) << "\n";
        out << "     median " << toString(s.median) << "   q1 " << toString(s.q1)
            << "   q3 " << toString(s.q3) << "   std dev " << toString(s.stdDev) << "\n";
        out << "     mode " << toString(s.mode) << " (" << s.modeCount << " times)\n";
    }
    out << "\n";

    out << "4. Correlation\n";
    if (numeric.getSize() >= 2) {
        int first = 0, second = 0;
        double r = session.strongestPair(first, second);
        out << "   Strongest pair : " << data.column(numeric[first]).name << " / "
            << data.column(numeric[second]).name << "   r = " << toString(r, 3) << "\n";
        int strong = 0;
        for (int i = 0; i < numeric.getSize(); i++)
            for (int j = i + 1; j < numeric.getSize(); j++) {
                double value = session.correlationOf(i, j);
                if (value >= 0.7 || value <= -0.7) strong++;
            }
        out << "   Pairs with |r| >= 0.7 : " << strong << "\n";
    } else {
        out << "   Not enough numeric columns.\n";
    }
    out << "\n";

    out << "5. Top-K\n";
    if (topKColumn >= 0 && topKColumn < data.columnCount() &&
        data.column(topKColumn).isNumeric) {
        DynamicArray<int> rows;
        session.topK(topKColumn, k, true, rows);
        out << "   The " << rows.getSize() << " largest values of "
            << data.column(topKColumn).name << "\n";
        for (int i = 0; i < rows.getSize(); i++)
            out << "   " << std::setw(3) << i + 1 << ". row " << std::setw(5) << rows[i] + 1
                << "   " << data.column(topKColumn).cells[rows[i]] << "\n";
    } else {
        out << "   No numeric column was chosen.\n";
    }
    out << "\n";

    out << "6. Index\n";
    if (session.getIndex().isBuilt()) {
        const ColumnIndex& index = session.getIndex();
        out << "   Column     : " << index.getColumnName() << "\n";
        out << "   Keys       : " << index.getKeyCount() << "\n";
        out << "   BST height : " << index.getHeight() << "\n";
        out << "   Build time : " << toString(index.getBuildMs(), 3) << " ms\n";
    } else {
        out << "   No index was built.\n";
    }
    out << "\n";

    out << "7. History (the last ten actions)\n";
    DynamicArray<HistoryEntry> entries = session.getHistory().getAll();
    int from = entries.getSize() > 10 ? entries.getSize() - 10 : 0;
    for (int i = from; i < entries.getSize(); i++)
        out << "   " << entries[i].time << "   " << entries[i].action
            << "   " << entries[i].detail << "\n";
    if (entries.getSize() == 0) out << "   Nothing has happened yet.\n";

    if (!extraText.empty()) out << "\n" << extraText;
    return out.str();
}

bool ReportGenerator::save(const std::string& text, const std::string& path, std::string& error) {
    std::ofstream file(path.c_str());
    if (!file) {
        error = "Cannot write the file: " + path;
        return false;
    }
    file << text;
    file.close();
    return true;
}
