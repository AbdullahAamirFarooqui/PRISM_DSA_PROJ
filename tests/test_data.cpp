// test_data.cpp
// Tests of the dataset, the CSV reader, the validator, the cleaner and the session.
#include "TestFramework.h"
#include "../src/Core/Session.h"
#include "../src/Core/Utils.h"
#include "../src/Data/CSVReader.h"
#include "../src/Data/DataValidator.h"
#include "../src/Data/DataCleaner.h"
#include <cstdio>
#include <fstream>
#include <sstream>

// Adds a row with three cells.
static void addRow(Dataset& data, const std::string& a, const std::string& b,
                   const std::string& c) {
    DynamicArray<std::string> cells;
    cells.pushBack(a);
    cells.pushBack(b);
    cells.pushBack(c);
    data.addRow(cells);
}

// A small table with one problem of every kind.
static Dataset messyDataset() {
    Dataset data;
    data.addColumn("Name", false);
    data.addColumn("Score", true);
    data.addColumn("City", false);
    addRow(data, "Ali", "10", "Karachi");
    addRow(data, "Bilal", "20", "Lahore");
    addRow(data, "Ali", "10", "Karachi");          // a duplicate of the first row
    addRow(data, "Sana", "", "Karachi");           // a missing score
    addRow(data, "Zain", "abc", "Lahore");         // an invalid score
    addRow(data, " Hina ", " 30 ", "Karachi");     // stray spaces
    data.setName("small.csv");
    data.setOriginalRows(6);
    return data;
}

static void writeText(const std::string& path, const std::string& text) {
    std::ofstream file(path.c_str());
    file << text;
}

TEST(CSVReader_SplitsLines) {
    DynamicArray<std::string> parts = splitLine("a,b,c", ',');
    CHECK_EQ(parts.getSize(), 3);
    CHECK(parts[1] == "b");
    parts = splitLine("a,\"b,c\",d", ',');
    CHECK_EQ(parts.getSize(), 3);
    CHECK(parts[1] == "b,c");
    CHECK(detectDelimiter("a,b,c") == ',');
    CHECK(detectDelimiter("a;b;c") == ';');
    CHECK(detectDelimiter("a\tb\tc") == '\t');
}

TEST(CSVReader_ReadsTextAndTypes) {
    std::istringstream in("Name,Score\nAli,10\nBilal,20\nSana,30\n");
    Dataset data;
    CHECK(readCSV(in, data));
    CHECK_EQ(data.rowCount(), 3);
    CHECK_EQ(data.columnCount(), 2);
    CHECK(data.column(0).name == "Name");
    CHECK(!data.column(0).isNumeric);
    CHECK(data.column(1).isNumeric);

    std::istringstream tricky("Name,Score\nAli,10\nBilal,twenty\nSana,30\nZain,40\nHina,50\n");
    Dataset mixed;
    CHECK(readCSV(tricky, mixed));
    CHECK(mixed.column(1).isNumeric);              // four of five cells are numbers
    CHECK(mixed.isInvalid(1, 1));

    std::istringstream blankLines("A,B\n1,2\n\n# a comment\n3,4\n");
    Dataset skipped;
    CHECK(readCSV(blankLines, skipped));
    CHECK_EQ(skipped.rowCount(), 2);

    std::istringstream empty("");
    Dataset none;
    CHECK(!readCSV(empty, none));
}

TEST(Dataset_MissingInvalidAndValues) {
    Dataset data = messyDataset();
    CHECK_EQ(data.rowCount(), 6);
    CHECK_EQ(data.columnCount(), 3);
    CHECK(data.describe() == "small.csv (6 rows x 3 columns)");
    CHECK_EQ(data.indexOfColumn("Score"), 1);
    CHECK_EQ(data.indexOfColumn("Nope"), -1);
    CHECK(data.isMissing(1, 3));
    CHECK(data.isInvalid(1, 4));
    CHECK(!data.isInvalid(1, 3));                   // a missing cell is not invalid
    CHECK(data.rowSignature(0) == data.rowSignature(2));
    CHECK(data.rowSignature(0) != data.rowSignature(1));

    DynamicArray<double> values = data.numericValues(1);
    CHECK_EQ(values.getSize(), 4);                  // 10, 20, 10, 30
    CHECK_EQ(data.numericColumns().getSize(), 1);

    data.removeRow(0);
    CHECK_EQ(data.rowCount(), 5);
    CHECK(data.column(0).cells[0] == "Bilal");
}

TEST(Validator_CountsProblems) {
    Dataset data = messyDataset();
    ValidationReport v = validateDataset(data);
    CHECK_EQ(v.rows, 6);
    CHECK_EQ(v.columns, 3);
    CHECK_EQ(v.totalMissing, 1);
    CHECK_EQ(v.totalInvalid, 1);
    CHECK_EQ(v.duplicateRows, 1);
    CHECK_EQ(v.duplicateRowsList[0], 2);
    CHECK_EQ(v.missingPerColumn[1], 1);
    CHECK_EQ(v.invalidPerColumn[1], 1);
    CHECK_EQ(v.distinctPerColumn[0], 5);
    CHECK_EQ(v.distinctPerColumn[2], 2);
    CHECK(v.completeness > 88.8 && v.completeness < 88.9);
}

TEST(Cleaner_FixesProblems) {
    Dataset data = messyDataset();
    CHECK_EQ(trimWhitespace(data), 2);              // " Hina " and " 30 "
    CHECK(data.column(0).cells[5] == "Hina");
    CHECK_EQ(removeDuplicateRows(data), 1);
    CHECK_EQ(data.rowCount(), 5);
    CHECK_EQ(fillMissingColumn(data, 1, FILL_MEDIAN), 1);
    CHECK_EQ(fixInvalidColumn(data, 1, FILL_MEDIAN), 1);

    ValidationReport v = validateDataset(data);
    CHECK_EQ(v.totalMissing, 0);
    CHECK_EQ(v.totalInvalid, 0);
    CHECK(v.completeness == 100);

    Dataset other = messyDataset();
    CHECK_EQ(dropRowsWithMissing(other), 1);
    CHECK_EQ(other.rowCount(), 5);
}

TEST(Cleaner_FillValues) {
    Dataset data = messyDataset();
    CHECK(fillValue(data, 1, FILL_ZERO) == 0);
    CHECK(fillValue(data, 1, FILL_MEAN) == 17.5);   // (10 + 20 + 10 + 30) / 4
    CHECK(fillValue(data, 1, FILL_MEDIAN) == 15);   // sorted: 10, 10, 20, 30
    CHECK(fillValue(data, 0, FILL_MEAN) == 0);      // a text column has no numbers

    // A text column is filled with its most common text.
    CHECK_EQ(fillMissingColumn(data, 2, FILL_MEDIAN), 0);
    data.column(2).cells[1] = "";
    CHECK_EQ(fillMissingColumn(data, 2, FILL_MEDIAN), 1);
    CHECK(data.column(2).cells[1] == "Karachi");
}

TEST(Session_CleansAndUndoes) {
    writeText("test_tmp.csv", "Name,Score\nAli,10\nBilal,20\nAli,10\nSana,\n");
    Session session;
    std::string error;
    CHECK(session.loadCSV("test_tmp.csv", error));
    CHECK(session.isLoaded());
    CHECK_EQ(session.report().duplicateRows, 1);
    CHECK_EQ(session.report().totalMissing, 1);

    CHECK_EQ(session.removeDuplicates(), 1);
    CHECK_EQ(session.fillMissingAll(FILL_MEDIAN), 1);
    CHECK_EQ(session.report().totalMissing, 0);
    CHECK_EQ(session.getUndoDepth(), 2);
    CHECK_EQ(session.getHistory().getSize(), 3);

    CHECK(session.undo());
    CHECK_EQ(session.report().totalMissing, 1);
    CHECK(session.undo());
    CHECK_EQ(session.report().duplicateRows, 1);
    CHECK(!session.undo());                         // nothing is left to undo
    CHECK(session.redo());
    CHECK_EQ(session.report().duplicateRows, 0);
    CHECK_EQ(session.getStats().getSize(), 1);
    CHECK(session.getStats()[0].mean == 15);        // 10, 20 and the filled 15
    remove("test_tmp.csv");
}

TEST(Session_ReportsMissingFiles) {
    Session session;
    std::string error;
    CHECK(!session.loadCSV("no_such_file.csv", error));
    CHECK(!error.empty());
    CHECK(!session.isLoaded());
    CHECK(!session.loadProject("no_such_file.sda", error));
    CHECK(!session.exportCSV("no_such_folder/out.csv", error));
    CHECK(!session.saveProject("no_such_folder/out.sda", error));
}

TEST(Session_AnalysisTopKAndIndex) {
    writeText("test_tmp.csv", "A,B\n1,2\n2,4\n3,6\n4,8\n5,10\n");
    Session session;
    std::string error;
    CHECK(session.loadCSV("test_tmp.csv", error));
    CHECK_EQ(session.getNumericColumns().getSize(), 2);
    CHECK(session.correlationOf(0, 1) > 0.9999);
    int first = 0, second = 0;
    CHECK(session.strongestPair(first, second) > 0.9999);
    CHECK_EQ(first, 0);
    CHECK_EQ(second, 1);

    DynamicArray<int> rows;
    session.topK(0, 2, true, rows);
    CHECK_EQ(rows[0], 4);                           // the value 5
    CHECK_EQ(rows[1], 3);                           // the value 4
    session.topK(0, 1, false, rows);
    CHECK_EQ(rows[0], 0);                           // the value 1

    session.buildIndex(0);
    CHECK_EQ(session.getIndex().getKeyCount(), 5);
    CHECK_EQ(session.getIndex().getHeight(), 5);    // the keys arrived in order
    int row = -1, compares = 0;
    CHECK(session.searchIndex(3, row, compares));
    CHECK_EQ(row, 2);
    CHECK(!session.searchIndex(9, row, compares));
    session.rangeQuery(2, 4, rows);
    CHECK_EQ(rows.getSize(), 3);
    remove("test_tmp.csv");
}
