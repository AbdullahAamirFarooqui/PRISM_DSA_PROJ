// test_files.cpp
// Tests of the CSV writer, the project file and the report.
#include "TestFramework.h"
#include "../src/Core/Session.h"
#include "../src/Data/CSVReader.h"
#include "../src/FileSystem/CSVWriter.h"
#include "../src/FileSystem/ProjectFile.h"
#include "../src/FileSystem/ReportGenerator.h"
#include <cstdio>
#include <fstream>
#include <sstream>

static void writeText(const std::string& path, const std::string& text) {
    std::ofstream file(path.c_str());
    file << text;
}

// Two rows and two columns.
static Dataset smallDataset() {
    Dataset data;
    data.addColumn("Name", false);
    data.addColumn("Score", true);
    DynamicArray<std::string> row;
    row.pushBack("Ali");
    row.pushBack("10");
    data.addRow(row);
    row[0] = "Bilal";
    row[1] = "20";
    data.addRow(row);
    data.setName("small.csv");
    data.setOriginalRows(2);
    return data;
}

TEST(CSVWriter_QuotesSpecialCells) {
    CHECK(csvCell("plain") == "plain");
    CHECK(csvCell("") == "");
    CHECK(csvCell("a,b") == "\"a,b\"");
    CHECK(csvCell("say \"hi\"") == "\"say \"\"hi\"\"\"");
}

TEST(CSVWriter_RoundTrip) {
    Dataset data = smallDataset();
    data.column(0).cells[1] = "Bilal, Jr.";          // a cell with a comma
    std::string text = datasetToCSV(data);

    std::istringstream in(text);
    Dataset again;
    CHECK(readCSV(in, again));
    CHECK_EQ(again.rowCount(), 2);
    CHECK(again.column(0).name == "Name");
    CHECK(again.column(0).cells[1] == "Bilal, Jr.");
    CHECK(again.column(1).isNumeric);

    std::string error;
    CHECK(saveCSV(data, "test_tmp.csv", error));
    Dataset fromFile;
    CHECK(loadCSV("test_tmp.csv", fromFile, error));
    CHECK_EQ(fromFile.rowCount(), 2);
    CHECK(fromFile.column(0).cells[1] == "Bilal, Jr.");
    remove("test_tmp.csv");

    CHECK(!saveCSV(data, "no_such_folder/test.csv", error));
    CHECK(!error.empty());
}

TEST(ProjectFile_SavesAndLoads) {
    Dataset data = smallDataset();
    HistoryLog history;
    history.add("Load file", "small.csv");
    history.add("Trim spaces", "0 cell(s)");
    std::string error;
    CHECK(saveProject(data, history, "test_tmp.sda", error));

    Dataset loaded;
    HistoryLog loadedHistory;
    CHECK(loadProject(loaded, loadedHistory, "test_tmp.sda", error));
    CHECK(loaded.getName() == "small.csv");
    CHECK_EQ(loaded.getOriginalRows(), 2);
    CHECK_EQ(loaded.rowCount(), 2);
    CHECK(loaded.column(1).cells[1] == "20");
    CHECK(loaded.column(1).isNumeric);
    CHECK_EQ(loadedHistory.getSize(), 2);
    CHECK(loadedHistory.getAll()[1].action == "Trim spaces");
    remove("test_tmp.sda");

    writeText("test_tmp.sda", "this is not a project file\n");
    CHECK(!loadProject(loaded, loadedHistory, "test_tmp.sda", error));
    CHECK(!error.empty());
    remove("test_tmp.sda");
    CHECK(!loadProject(loaded, loadedHistory, "missing.sda", error));
}

TEST(Report_HasEverySection) {
    writeText("test_tmp.csv", "A,B\n1,2\n2,4\n3,6\n");
    Session session;
    std::string error;
    CHECK(session.loadCSV("test_tmp.csv", error));
    session.buildIndex(0);
    std::string report = session.buildReport(0, 2, "extra text");

    CHECK(report.find("1. Dataset") != std::string::npos);
    CHECK(report.find("2. Data quality") != std::string::npos);
    CHECK(report.find("3. Statistics") != std::string::npos);
    CHECK(report.find("4. Correlation") != std::string::npos);
    CHECK(report.find("5. Top-K") != std::string::npos);
    CHECK(report.find("6. Index") != std::string::npos);
    CHECK(report.find("7. History") != std::string::npos);
    CHECK(report.find("r = 1.000") != std::string::npos);
    CHECK(report.find("extra text") != std::string::npos);

    CHECK(ReportGenerator::save(report, "test_tmp_report.txt", error));
    CHECK(!ReportGenerator::save(report, "no_such_folder/report.txt", error));
    remove("test_tmp.csv");
    remove("test_tmp_report.txt");
}
