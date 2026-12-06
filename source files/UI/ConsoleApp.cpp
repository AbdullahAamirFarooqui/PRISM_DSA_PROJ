// ConsoleApp.cpp
// The console front end: a menu for interactive use and a command line mode.
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include "../Core/Session.h"
#include "../Core/Utils.h"
#include "../Algorithms/Sorting.h"
#include "../Algorithms/Searching.h"
#include "../DSA/Graph.h"
#include "../FileSystem/ReportGenerator.h"

using namespace std;

Session session;

// ---- small input helpers -----------------------------------------------------

int readInt(const string& prompt, int low, int high) {
    while (true) {
        cout << prompt;
        string line;
        if (!getline(cin, line)) return low;
        string text = trim(line);
        bool digitsOnly = !text.empty();
        for (size_t i = 0; i < text.size(); i++)
            if (text[i] < '0' || text[i] > '9') digitsOnly = false;
        if (digitsOnly) {
            int value = atoi(text.c_str());
            if (value >= low && value <= high) return value;
        }
        cout << "  Please enter a number from " << low << " to " << high << ".\n";
    }
}

string readLine(const string& prompt) {
    cout << prompt;
    string line;
    getline(cin, line);
    return trim(line);
}

bool askYesNo(const string& question) {
    string answer = readLine(question + " (y/n): ");
    return answer == "y" || answer == "Y" || answer == "yes";
}

void pause() {
    cout << "\nPress Enter to continue...";
    string line;
    getline(cin, line);
}

bool requireData() {
    if (session.isLoaded()) return true;
    cout << "  Load a CSV file first (menu 1).\n";
    pause();
    return false;
}

// The name of a numeric column. The position is its place in getNumericColumns().
string numericName(int position) {
    return session.dataset().column(session.getNumericColumns()[position]).name;
}

// The position of the first numeric column, or -1 when there is none.
int firstNumericColumn() {
    if (session.getNumericColumns().isEmpty()) return -1;
    return session.getNumericColumns()[0];
}

// Shows the columns with their numbers and returns the chosen column, or -1.
int chooseColumn(const string& prompt, bool numericOnly) {
    const Dataset& data = session.dataset();
    for (int c = 0; c < data.columnCount(); c++)
        cout << "  " << setw(3) << c + 1 << ". " << data.column(c).name
             << (data.column(c).isNumeric ? "  (numeric)" : "  (text)") << "\n";
    int choice = readInt(prompt, 1, data.columnCount());
    if (numericOnly && !data.column(choice - 1).isNumeric) {
        cout << "  Please choose a numeric column.\n";
        return -1;
    }
    return choice - 1;
}

FillStrategy chooseStrategy() {
    cout << "  1. Mean   2. Median   3. Zero\n";
    int choice = readInt("  Strategy: ", 1, 3);
    if (choice == 1) return FILL_MEAN;
    if (choice == 2) return FILL_MEDIAN;
    return FILL_ZERO;
}

// ---- shared parts ------------------------------------------------------------

// Builds a graph whose vertices are the numeric columns and whose edges are the
// pairs with a strong correlation.
Graph buildCorrelationGraph(double threshold) {
    int n = session.getNumericColumns().getSize();
    Graph graph(n);
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++) {
            double r = session.correlationOf(i, j);
            if (r >= threshold || r <= -threshold) graph.addEdge(i, j, r);
        }
    return graph;
}

// Sorts the first n numbers of a column with every sorting algorithm and
// returns the result as text.
string sortingBenchmark(int columnIndex, int n) {
    DynamicArray<double> values = session.dataset().numericValues(columnIndex);
    if (values.getSize() < n) n = values.getSize();
    if (n <= 0) return "";

    double* original = new double[n];
    double* a = new double[n];
    for (int i = 0; i < n; i++) original[i] = values[i];

    ostringstream out;
    out << "8. Sorting benchmark (" << n << " values of '"
        << session.dataset().column(columnIndex).name << "')\n";
    out << "   Algorithm        Comparisons   Time (ms)\n";
    for (int which = 0; which < 5; which++) {
        for (int i = 0; i < n; i++) a[i] = original[i];
        string name = "";
        int compares = 0;
        double start = nowMs();
        if (which == 0) { name = "Bubble sort";    compares = bubbleSort(a, n); }
        if (which == 1) { name = "Selection sort"; compares = selectionSort(a, n); }
        if (which == 2) { name = "Insertion sort"; compares = insertionSort(a, n); }
        if (which == 3) { name = "Merge sort";     compares = mergeSort(a, n); }
        if (which == 4) { name = "Quick sort";     compares = quickSort(a, n); }
        out << "   " << left << setw(16) << name << right << setw(12) << compares
            << setw(12) << toString(nowMs() - start, 3) << "\n";
    }
    delete[] a;
    delete[] original;
    return out.str();
}

// Runs the whole analysis and prints one line for every step.
void runPipeline(bool dedupe, bool fill, bool fix, const string& reportPath, int topK, int bench) {
    cout << "Batch pipeline:\n";
    double total = nowMs();
    double step = nowMs();

    session.analyze();
    cout << "  validate      " << fixed << setprecision(2) << (nowMs() - step) << " ms  "
         << session.report().totalMissing << " missing, "
         << session.report().totalInvalid << " invalid, "
         << session.report().duplicateRows << " duplicate row(s)\n";

    step = nowMs();
    if (dedupe || fill || fix) {
        int trimmed = session.trimSpaces();
        int removed = dedupe ? session.removeDuplicates() : 0;
        int filled = fill ? session.fillMissingAll(FILL_MEDIAN) : 0;
        int fixedCount = fix ? session.fixInvalidAll(FILL_MEDIAN) : 0;
        cout << "  clean         " << (nowMs() - step) << " ms  trimmed " << trimmed
             << " cell(s), removed " << removed << " row(s), filled " << filled
             << " cell(s), corrected " << fixedCount << " cell(s)\n";
    } else {
        cout << "  clean         " << (nowMs() - step) << " ms  nothing to clean\n";
    }

    step = nowMs();
    int topColumn = firstNumericColumn();
    if (topColumn >= 0) session.buildIndex(topColumn);
    cout << "  index         " << (nowMs() - step) << " ms  BST height "
         << session.getIndex().getHeight() << ", keys " << session.getIndex().getKeyCount() << "\n";

    step = nowMs();
    session.analyze();
    cout << "  statistics    " << (nowMs() - step) << " ms  "
         << session.getNumericColumns().getSize() << " numeric column(s)\n";

    step = nowMs();
    int first = 0, second = 0;
    double r = session.strongestPair(first, second);
    cout << "  correlation   " << (nowMs() - step) << " ms  ";
    if (session.getNumericColumns().getSize() >= 2)
        cout << "strongest pair " << numericName(first) << " / " << numericName(second)
             << " r = " << toString(r, 3) << "\n";
    else
        cout << "not enough numeric columns\n";

    step = nowMs();
    DynamicArray<int> rows;
    if (topColumn >= 0) session.topK(topColumn, topK, true, rows);
    cout << "  top-k         " << (nowMs() - step) << " ms  top " << rows.getSize()
         << " of '" << (topColumn >= 0 ? session.dataset().column(topColumn).name : "-") << "'\n";

    step = nowMs();
    Graph graph = buildCorrelationGraph(0.7);
    cout << "  graph         " << (nowMs() - step) << " ms  " << graph.getVertexCount()
         << " vertices, " << graph.getEdgeCount() << " edge(s), "
         << graph.countComponents() << " component(s)\n";

    step = nowMs();
    string extra = topColumn >= 0 ? sortingBenchmark(topColumn, bench > 0 ? bench : 2000) : "";
    string report = session.buildReport(topColumn, topK, extra);
    string error;
    bool saved = reportPath.empty() || ReportGenerator::save(report, reportPath, error);
    cout << "  report        " << (nowMs() - step) << " ms  "
         << (saved ? "written to " + reportPath : error) << "\n";
    cout << "  total         " << (nowMs() - total) << " ms\n";
}

// ---- menu actions ------------------------------------------------------------

void loadCsv() {
    string path = readLine("  CSV file name: ");
    string error;
    if (session.loadCSV(path, error)) cout << "  Loaded " << session.dataset().describe() << ".\n";
    else cout << "  " << error << "\n";
    pause();
}

void showDataset() {
    if (!requireData()) return;
    const Dataset& data = session.dataset();
    int count = readInt("  How many rows to show? ", 1, data.rowCount());
    cout << "      ";
    for (int c = 0; c < data.columnCount(); c++) cout << left << setw(14) << data.column(c).name;
    cout << right << "\n";
    for (int r = 0; r < count; r++) {
        cout << setw(5) << r + 1 << " ";
        for (int c = 0; c < data.columnCount(); c++) cout << left << setw(14) << data.column(c).cells[r];
        cout << right << "\n";
    }
    pause();
}

void showQuality() {
    if (!requireData()) return;
    const ValidationReport& v = session.report();
    cout << "  Rows: " << v.rows << "   Columns: " << v.columns << "\n";
    cout << "  Missing cells  : " << v.totalMissing << "\n";
    cout << "  Invalid cells  : " << v.totalInvalid << "\n";
    cout << "  Duplicate rows : " << v.duplicateRows << "\n";
    cout << "  Completeness   : " << toString(v.completeness) << " %\n\n";
    cout << left << setw(20) << "  Column" << right << setw(9) << "Missing" << setw(9)
         << "Invalid" << setw(10) << "Distinct" << "\n";
    for (int c = 0; c < v.columns; c++)
        cout << left << setw(20) << "  " + session.dataset().column(c).name << right
             << setw(9) << v.missingPerColumn[c] << setw(9) << v.invalidPerColumn[c]
             << setw(10) << v.distinctPerColumn[c] << "\n";
    pause();
}

void cleanMenu() {
    if (!requireData()) return;
    while (true) {
        cout << "\n  CLEAN DATA\n"
             << "  1. Remove duplicate rows\n"
             << "  2. Remove rows with missing values\n"
             << "  3. Fill missing values in every column\n"
             << "  4. Fill missing values in one column\n"
             << "  5. Correct invalid values in one column\n"
             << "  6. Trim spaces from every cell\n"
             << "  0. Back\n";
        int choice = readInt("  Choice: ", 0, 6);
        if (choice == 0) return;
        int column = -1;
        if (choice == 4 || choice == 5) {
            column = chooseColumn("  Column number: ", true);
            if (column < 0) continue;
        }
        int changed = 0;
        if (choice == 1) changed = session.removeDuplicates();
        if (choice == 2) changed = session.removeRowsWithMissing();
        if (choice == 3) changed = session.fillMissingAll(chooseStrategy());
        if (choice == 4) changed = session.fillMissing(column, chooseStrategy());
        if (choice == 5) changed = session.fixInvalid(column, chooseStrategy());
        if (choice == 6) changed = session.trimSpaces();
        cout << "  Changed " << changed << " cell(s) or row(s). Menu 5 takes it back.\n";
        pause();
    }
}

void undoRedoMenu() {
    if (!requireData()) return;
    cout << "  1. Undo (" << session.getUndoDepth() << " step(s) available)\n"
         << "  2. Redo (" << session.getRedoDepth() << " step(s) available)\n";
    int choice = readInt("  Choice: ", 1, 2);
    bool done = choice == 1 ? session.undo() : session.redo();
    cout << (done ? "  Done.\n" : "  There is nothing to do.\n");
    pause();
}

void showStatistics() {
    if (!requireData()) return;
    for (int i = 0; i < session.getNumericColumns().getSize(); i++) {
        const ColumnStats& s = session.getStats()[i];
        cout << "  " << numericName(i) << "\n"
             << "    count " << s.count << "   min " << toString(s.min) << "   max "
             << toString(s.max) << "   mean " << toString(s.mean) << "\n"
             << "    median " << toString(s.median) << "   q1 " << toString(s.q1)
             << "   q3 " << toString(s.q3) << "   std dev " << toString(s.stdDev) << "\n"
             << "    mode " << toString(s.mode) << " (" << s.modeCount << " times)\n";
    }
    pause();
}

void showCorrelation() {
    if (!requireData()) return;
    int n = session.getNumericColumns().getSize();
    if (n < 2) {
        cout << "  Not enough numeric columns.\n";
        pause();
        return;
    }
    cout << "  " << left << setw(12) << "";
    for (int j = 0; j < n; j++) cout << right << setw(12) << numericName(j).substr(0, 11);
    cout << "\n";
    for (int i = 0; i < n; i++) {
        cout << "  " << left << setw(12) << numericName(i).substr(0, 11) << right;
        for (int j = 0; j < n; j++) cout << setw(12) << toString(session.correlationOf(i, j), 3);
        cout << "\n";
    }
    int first = 0, second = 0;
    double r = session.strongestPair(first, second);
    cout << "  Strongest pair: " << numericName(first) << " / " << numericName(second)
         << "   r = " << toString(r, 3) << "\n";
    pause();
}

void graphMenu() {
    if (!requireData()) return;
    int n = session.getNumericColumns().getSize();
    if (n == 0) {
        cout << "  No numeric columns.\n";
        pause();
        return;
    }
    double threshold = 0.7;
    string text = readLine("  Show pairs with |r| of at least (Enter = 0.7): ");
    if (!text.empty() && !toDouble(text, threshold)) threshold = 0.7;

    Graph graph = buildCorrelationGraph(threshold);
    cout << "  Vertices: " << n << "   Edges: " << graph.getEdgeCount()
         << "   Components: " << graph.countComponents() << "\n";
    for (int v = 0; v < n; v++) {
        cout << "  " << numericName(v) << " is connected to:";
        const DynamicArray<Edge>& edges = graph.edgesOf(v);
        for (int i = 0; i < edges.getSize(); i++)
            cout << " " << numericName(edges[i].to) << " (" << toString(edges[i].weight, 3) << ")";
        cout << "\n";
    }

    int start = readInt("  Start vertex for the searches (1 to " + to_string(n) + "): ", 1, n) - 1;
    DynamicArray<int> bfs = graph.breadthFirst(start);
    DynamicArray<int> dfs = graph.depthFirstSearch(start);
    cout << "  BFS order:";
    for (int i = 0; i < bfs.getSize(); i++) cout << " " << numericName(bfs[i]);
    cout << "\n  DFS order:";
    for (int i = 0; i < dfs.getSize(); i++) cout << " " << numericName(dfs[i]);
    cout << "\n";
    pause();
}

void topKMenu() {
    if (!requireData()) return;
    int column = chooseColumn("  Column number: ", true);
    if (column < 0) return;
    int k = readInt("  How many rows (K)? ", 1, session.dataset().rowCount());
    bool largest = askYesNo("  The largest values?");
    DynamicArray<int> rows;
    session.topK(column, k, largest, rows);
    for (int i = 0; i < rows.getSize(); i++)
        cout << "  " << setw(3) << i + 1 << ". row " << setw(5) << rows[i] + 1 << "   "
             << session.dataset().column(column).cells[rows[i]] << "\n";
    pause();
}

void indexMenu() {
    if (!requireData()) return;
    int column = chooseColumn("  Column number to index: ", true);
    if (column < 0) return;
    session.buildIndex(column);
    const ColumnIndex& index = session.getIndex();
    cout << "  Keys: " << index.getKeyCount() << "   BST height: " << index.getHeight()
         << "   Build time: " << toString(index.getBuildMs(), 3) << " ms\n";

    double key = 0;
    if (toDouble(readLine("  Value to search for: "), key)) {
        int row = 0, compares = 0;
        if (session.searchIndex(key, row, compares))
            cout << "  Found in row " << row + 1 << " after " << compares << " comparison(s).\n";
        else
            cout << "  Not found after " << compares << " comparison(s).\n";
    }

    double low = 0, high = 0;
    if (toDouble(readLine("  Lowest value of a range: "), low) &&
        toDouble(readLine("  Highest value of the range: "), high)) {
        DynamicArray<int> rows;
        session.rangeQuery(low, high, rows);
        cout << "  " << rows.getSize() << " row(s) have a value in this range.\n";
    }
    pause();
}

void algorithmLab() {
    if (!requireData()) return;
    int column = chooseColumn("  Column number: ", true);
    if (column < 0) return;
    int n = readInt("  How many values to sort? ", 1, session.dataset().rowCount());
    cout << sortingBenchmark(column, n);

    // The search uses the sorted values, so the array is sorted again first.
    DynamicArray<double> values = session.dataset().numericValues(column);
    if (values.getSize() == 0) return;
    int count = values.getSize();
    double* sorted = new double[count];
    for (int i = 0; i < count; i++) sorted[i] = values[i];
    mergeSort(sorted, count);

    double key = sorted[count / 2];
    int linearCompares = 0, binaryCompares = 0;
    double start = nowMs();
    int linearPosition = linearSearch(sorted, count, key, linearCompares);
    double linearTime = nowMs() - start;
    start = nowMs();
    int binaryPosition = binarySearch(sorted, count, key, binaryCompares);
    double binaryTime = nowMs() - start;
    cout << "\n   Searching for " << toString(key) << " in " << count << " sorted values\n";
    cout << "   Linear search   position " << setw(6) << linearPosition << "   comparisons "
         << setw(6) << linearCompares << "   time " << toString(linearTime, 3) << " ms\n";
    cout << "   Binary search   position " << setw(6) << binaryPosition << "   comparisons "
         << setw(6) << binaryCompares << "   time " << toString(binaryTime, 3) << " ms\n";
    delete[] sorted;
    pause();
}

void pipelineMenu() {
    if (!requireData()) return;
    bool dedupe = askYesNo("  Remove duplicate rows?");
    bool fill = askYesNo("  Fill missing values with the median?");
    bool fix = askYesNo("  Correct invalid values with the median?");
    string reportPath = readLine("  Report file name (Enter = no report): ");
    runPipeline(dedupe, fill, fix, reportPath, 5, 0);
    pause();
}

void showHistory() {
    DynamicArray<HistoryEntry> entries = session.getHistory().getAll();
    if (entries.getSize() == 0) cout << "  Nothing has happened yet.\n";
    for (int i = 0; i < entries.getSize(); i++)
        cout << "  " << entries[i].time << "   " << entries[i].action << "   "
             << entries[i].detail << "\n";
    pause();
}

void fileMenu() {
    cout << "\n  FILES\n"
         << "  1. Save project (.sda)\n"
         << "  2. Load project (.sda)\n"
         << "  3. Export the dataset to CSV\n"
         << "  4. Save the analysis report\n"
         << "  0. Back\n";
    int choice = readInt("  Choice: ", 0, 4);
    if (choice == 0) return;
    if (choice != 2 && !requireData()) return;

    string path = readLine("  File name: ");
    string error;
    bool done = false;
    if (choice == 1) done = session.saveProject(path, error);
    if (choice == 2) done = session.loadProject(path, error);
    if (choice == 3) done = session.exportCSV(path, error);
    if (choice == 4)
        done = ReportGenerator::save(session.buildReport(firstNumericColumn(), 5, ""), path, error);
    cout << (done ? "  Done.\n" : "  " + error + "\n");
    pause();
}

void printMainMenu() {
    cout << "\n" << string(60, '=') << "\n";
    cout << "  PRISM - Scientific Data Analyzer\n";
    if (session.isLoaded()) {
        const ValidationReport& v = session.report();
        cout << "  " << session.dataset().describe() << "\n";
        cout << "  " << v.totalMissing << " missing, " << v.totalInvalid << " invalid, "
             << v.duplicateRows << " duplicate row(s)   Undo: " << session.getUndoDepth()
             << "   Redo: " << session.getRedoDepth() << "\n";
    } else {
        cout << "  No dataset loaded.\n";
    }
    cout << string(60, '-') << "\n"
         << "  1. Load a CSV file\n"
         << "  2. Show the dataset\n"
         << "  3. Data quality report\n"
         << "  4. Clean the data\n"
         << "  5. Undo / Redo\n"
         << "  6. Descriptive statistics\n"
         << "  7. Correlation matrix\n"
         << "  8. Relationship graph\n"
         << "  9. Top-K ranking\n"
         << " 10. Index a column\n"
         << " 11. Algorithm Lab\n"
         << " 12. Run the batch pipeline\n"
         << " 13. Operation history\n"
         << " 14. Files: project, CSV export, report\n"
         << "  0. Exit\n";
}

// ---- command line mode -------------------------------------------------------

void printHelp() {
    cout << "PRISM - Scientific Data Analyzer\n"
         << "  (no options)            start the menu\n"
         << "  --load <file.csv>       load a CSV file\n"
         << "  --pipeline              run the whole analysis\n"
         << "  --dedupe                pipeline: remove duplicate rows\n"
         << "  --fill                  pipeline: fill missing values with the median\n"
         << "  --fixinvalid            pipeline: correct invalid values with the median\n"
         << "  --report <file.txt>     write the analysis report\n"
         << "  --export <file.csv>     export the (cleaned) dataset\n"
         << "  --save <file.sda>       save the session as a project file\n"
         << "  --topk <n>              number of rows for the Top-K section\n"
         << "  --bench <n>             values used by the sorting benchmark\n"
         << "                          (0 = default 2000)\n";
}

int runCommandLine(int argc, char** argv) {
    string loadPath, reportPath, exportPath, savePath;
    bool pipeline = false, dedupe = false, fill = false, fix = false;
    int topK = 5, bench = 0;

    for (int i = 1; i < argc; i++) {
        string option = argv[i];
        bool hasValue = i + 1 < argc;
        if (option == "--help") { printHelp(); return 0; }
        else if (option == "--load" && hasValue) loadPath = argv[++i];
        else if (option == "--report" && hasValue) reportPath = argv[++i];
        else if (option == "--export" && hasValue) exportPath = argv[++i];
        else if (option == "--save" && hasValue) savePath = argv[++i];
        else if (option == "--topk" && hasValue) topK = atoi(argv[++i]);
        else if (option == "--bench" && hasValue) bench = atoi(argv[++i]);
        else if (option == "--pipeline") pipeline = true;
        else if (option == "--dedupe") dedupe = true;
        else if (option == "--fill") fill = true;
        else if (option == "--fixinvalid") fix = true;
        else { cout << "Unknown option: " << option << "\n"; return 2; }
    }

    string error;
    if (!loadPath.empty()) {
        if (!session.loadCSV(loadPath, error)) { cout << error << "\n"; return 1; }
        cout << "Loaded " << session.dataset().describe() << "\n";
    }
    if (pipeline) {
        runPipeline(dedupe, fill, fix, reportPath, topK, bench);
    } else if (!reportPath.empty()) {
        int column = firstNumericColumn();
        string extra = column >= 0 ? sortingBenchmark(column, bench > 0 ? bench : 2000) : "";
        if (!ReportGenerator::save(session.buildReport(column, topK, extra), reportPath, error)) {
            cout << error << "\n";
            return 1;
        }
        cout << "Report written to " << reportPath << "\n";
    }
    if (!exportPath.empty()) {
        if (!session.exportCSV(exportPath, error)) { cout << error << "\n"; return 1; }
        cout << "Dataset exported to " << exportPath << "\n";
    }
    if (!savePath.empty()) {
        if (!session.saveProject(savePath, error)) { cout << error << "\n"; return 1; }
        cout << "Project saved to " << savePath << "\n";
    }
    if (loadPath.empty() && !pipeline && reportPath.empty() && exportPath.empty() && savePath.empty()) {
        cout << "Nothing to do. Use --help to see the options.\n";
        return 2;
    }
    return 0;
}

int main(int argc, char** argv) {
    if (argc > 1) return runCommandLine(argc, argv);

    while (true) {
        printMainMenu();
        int choice = readInt("  Choice: ", 0, 14);
        if (choice == 0) { cout << "Goodbye.\n"; return 0; }
        if (choice == 1) loadCsv();
        if (choice == 2) showDataset();
        if (choice == 3) showQuality();
        if (choice == 4) cleanMenu();
        if (choice == 5) undoRedoMenu();
        if (choice == 6) showStatistics();
        if (choice == 7) showCorrelation();
        if (choice == 8) graphMenu();
        if (choice == 9) topKMenu();
        if (choice == 10) indexMenu();
        if (choice == 11) algorithmLab();
        if (choice == 12) pipelineMenu();
        if (choice == 13) showHistory();
        if (choice == 14) fileMenu();
    }
}
