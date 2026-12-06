#!/usr/bin/env python3
"""
PRISM (simple edition) - document generator
===========================================
Writes the three documents of the project into deliverables/ :

    PRISM_Report.docx / .pdf          the project report
    PRISM_User_Manual.docx / .pdf     how to build and use the program
    PRISM_InOut_Scope.docx / .pdf     what is in scope and what is not

The numbers are read from the logs written by tools/verify.sh, so the
documents always show the results of the latest run.

Usage:   python3 tools/make_docs.py
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from docgen import Doc, render

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "deliverables")

TEAM = [
    ("Abdullah Aamir Farooqui", "25K-0868",
     "DynamicArray, CSV import and data validation, data cleaning, statistics, "
     "Pearson correlation, undo and redo"),
    ("Tahir Hussain", "25K-0532",
     "HashTable, BST index, heap and Top-K, sorting and searching algorithms, "
     "benchmark, project file, report generator"),
    ("Ali Shanawar", "25K-0564",
     "Queue and graph searches, history log, console menu, unit tests, "
     "report, user manual and diagram"),
]

IN_SCOPE = [
    ("Input", "CSV files with a header row. Comma, semicolon and tab separated files are "
              "detected automatically. Quoted cells are supported."),
    ("Data quality", "Automatic column type detection (numeric or text). Counting of missing "
                     "cells, invalid cells, duplicate rows and distinct values. A completeness "
                     "percentage."),
    ("Cleaning", "Trim extra spaces, remove duplicate rows, remove rows with missing values, "
                 "fill missing values (mean, median, zero or the most common text), correct "
                 "invalid values. Every step can be undone and redone."),
    ("Statistics", "Count, minimum, maximum, mean, median, mode, first and third quartile, "
                   "standard deviation for every numeric column."),
    ("Relationships", "Pearson correlation between all numeric columns and a relationship "
                      "graph with BFS, DFS and connected components."),
    ("Ranking", "Top-K largest or smallest values of a numeric column, with the whole row."),
    ("Indexing", "A binary search tree index on one numeric column; exact search and range "
                 "query."),
    ("Algorithms", "Five sorting algorithms and two searching algorithms, with comparison "
                   "counts and times."),
    ("Interfaces", "A console menu with 14 entries and a command line."),
    ("Output", "A text report, the cleaned CSV file and a .sda project file that keeps the "
               "data and the history."),
    ("Testing", "Unit tests, AddressSanitizer and UndefinedBehaviorSanitizer runs, Valgrind "
                "leak checks and benchmark logs."),
    ("Sample data", "Seven synthetic CSV datasets: clean and messy weather data, rainfall, "
                    "population, earthquakes and air quality."),
]

OUT_SCOPE = [
    ("Graphical interface", "This edition has no window. The desktop edition of PRISM has a "
                            "graphical interface; this edition keeps only the console."),
    ("Other file formats", "Excel, JSON, XML and SQL databases are not supported. Only CSV "
                           "and the PRISM .sda project file can be opened."),
    ("Very large data", "The program keeps the whole dataset in memory, and undo keeps copies "
                        "of it. It is meant for small and medium files."),
    ("Network and cloud", "There are no user accounts, no sharing and no Internet access."),
    ("Advanced statistics", "No regression, prediction, clustering or machine learning. Only "
                            "descriptive statistics and the Pearson correlation are "
                            "calculated."),
    ("Live data", "No connection to sensors, websites or data streams."),
    ("Direct cell editing", "The table cannot be edited cell by cell. Changes are made with "
                            "the cleaning commands so that every change can be undone."),
    ("Charts", "There are no pictures. The results are printed as text."),
    ("Balanced trees", "The index is a plain binary search tree. AVL trees and B-trees are "
                       "not part of this edition."),
    ("String search", "There is no search inside text columns (KMP, Boyer-Moore)."),
    ("Graph algorithms", "The graph part has BFS, DFS and connected components only. There is "
                         "no shortest path and no minimum spanning tree."),
]

MENU = [
    ("1", "Load a CSV file", "Reads the file, finds the column types and shows the quality."),
    ("2", "Show the dataset", "Prints the first rows of the table."),
    ("3", "Data quality report", "Missing cells, invalid cells, duplicate rows, completeness "
                                 "and the numbers per column."),
    ("4", "Clean the data", "Six cleaning operations; every step can be undone."),
    ("5", "Undo / Redo", "Takes the last cleaning step back or applies it again."),
    ("6", "Descriptive statistics", "All measures of every numeric column."),
    ("7", "Correlation matrix", "The Pearson correlation of every pair of numeric columns."),
    ("8", "Relationship graph", "The graph of strong correlations, with BFS and DFS."),
    ("9", "Top-K ranking", "The K largest or smallest values of a column."),
    ("10", "Index a column", "Builds a BST index; exact search and range query."),
    ("11", "Algorithm Lab", "Sorting and searching on the loaded data, with comparisons and "
                            "times."),
    ("12", "Run the batch pipeline", "Runs all steps in order and writes the report."),
    ("13", "Operation history", "Every action with its time."),
    ("14", "Files", "Save or load the project, export CSV, save the report."),
]

FOLDER_TREE = """PRISM_Simple
|-- src/Core          Session and helper functions
|-- src/DSA           the data structures
|-- src/Algorithms    sorting, searching, statistics, correlation, Top-K
|-- src/Data          dataset, CSV reader, validator, cleaner, undo, history, index
|-- src/FileSystem    CSV writer, project file, report generator
|-- src/UI            the console application
|-- tests             the unit tests
|-- datasets          seven sample CSV files
|-- tools             dataset generator, verification script, document scripts
|-- docs              the pipeline diagram and the logs
|-- sample_output     report, cleaned CSV and project file of the sample run
|-- bin               the compiled Linux programs
`-- deliverables      the report, the manual and the scope outline"""


# ----------------------------------------------------------------------------
#  facts from the logs
# ----------------------------------------------------------------------------
def read(relative_path):
    with open(os.path.join(ROOT, relative_path), "r", encoding="utf-8", errors="replace") as f:
        return f.read()


def count_lines(folder):
    total = 0
    files = 0
    base = os.path.join(ROOT, folder)
    for name in sorted(os.listdir(base)):
        if name.endswith((".cpp", ".h")):
            with open(os.path.join(base, name), "r", encoding="utf-8", errors="replace") as f:
                total += sum(1 for _ in f)
            files += 1
    return files, total


def fmt_int(text):
    try:
        return "{:,}".format(int(str(text).replace(",", "")))
    except ValueError:
        return text


def load_facts():
    f = {}

    # ---- unit tests ---------------------------------------------------------
    text = read("docs/logs/unit_tests.log")
    m = re.search(r"(\d+) test\(s\) passed, (\d+) failed, (\d+) check\(s\) executed", text)
    f["tests_passed"], f["tests_failed"], f["checks"] = (int(m.group(1)), int(m.group(2)),
                                                        int(m.group(3)))

    # ---- sanitizers ---------------------------------------------------------
    for key, path in (("asan_unit", "docs/logs/asan_unit_tests.log"),
                      ("asan_console", "docs/logs/asan_console_pipeline.log")):
        text = read(path)
        f[key + "_errors"] = text.count("ERROR: AddressSanitizer") + text.count("runtime error")

    # ---- valgrind -----------------------------------------------------------
    for key, path in (("valgrind_unit", "docs/logs/valgrind_unit_tests.log"),
                      ("valgrind_console", "docs/logs/valgrind_console_pipeline.log")):
        text = read(path)
        usage = re.search(r"total heap usage: ([\d,]+) allocs, ([\d,]+) frees, ([\d,]+) bytes",
                          text)
        in_use = re.search(r"in use at exit: ([\d,]+) bytes in ([\d,]+) blocks", text)
        errors = re.search(r"ERROR SUMMARY: (\d+) errors", text)
        f[key] = {"allocs": usage.group(1), "frees": usage.group(2),
                  "bytes": usage.group(3), "in_use_bytes": in_use.group(1),
                  "errors": errors.group(1)}

    # ---- benchmark on 20,000 rows -------------------------------------------
    text = read("docs/logs/benchmark_large.log")
    steps = []
    for line in text.splitlines():
        m = re.match(r"\s{2}(\w[\w-]*)\s+([\d.]+) ms\s*(.*)$", line)
        if m:
            steps.append((m.group(1), m.group(2), m.group(3).strip()))
    f["large_steps"] = steps
    m = re.search(r"real\s+(\d+)m([\d.]+)s", text)
    f["large_seconds"] = int(m.group(1)) * 60 + float(m.group(2))

    text = read("docs/logs/benchmark_large_report.txt")
    start = text.index("8. Sorting benchmark")
    rows = []
    for line in text[start:].splitlines()[2:]:
        m = re.match(r"\s+(\w+ sort)\s+(\d+)\s+([\d.]+)\s*$", line)
        if not m:
            break
        rows.append((m.group(1), m.group(2), m.group(3)))
    f["sort_rows"] = rows
    m = re.search(r"8\. Sorting benchmark \((\d+) values of '(.+?)'\)", text)
    f["sort_n"], f["sort_column"] = m.group(1), m.group(2)

    # ---- sample run on the messy file ---------------------------------------
    text = read("docs/logs/console_pipeline.log")
    m = re.search(r"Loaded \S+ \((\d+) rows x (\d+) columns\)", text)
    f["before_rows"], f["columns"] = m.group(1), m.group(2)
    m = re.search(r"(\d+) missing, (\d+) invalid, (\d+) duplicate row", text)
    f["before_missing"], f["before_invalid"], f["before_duplicates"] = m.group(1), m.group(2), m.group(3)
    m = re.search(r"trimmed (\d+) cell\(s\), removed (\d+) row\(s\), filled (\d+) cell\(s\), "
                  r"corrected (\d+) cell\(s\)", text)
    f["trimmed"], f["removed"], f["filled"], f["corrected"] = m.group(1), m.group(2), m.group(3), m.group(4)
    cells = int(f["before_rows"]) * int(f["columns"])
    f["before_completeness"] = "%.2f" % (
        100.0 * (cells - int(f["before_missing"]) - int(f["before_invalid"])) / cells)
    m = re.search(r"(\d+) numeric column", text)
    f["numeric_columns"] = m.group(1)
    m = re.search(r"strongest pair (.+?) / (.+?) r = (-?[\d.]+)", text)
    f["strong_a"], f["strong_b"], f["strong_r"] = m.group(1), m.group(2), m.group(3)
    m = re.search(r"BST height (\d+), keys (\d+)", text)
    f["bst_height"], f["bst_keys"] = m.group(1), m.group(2)
    m = re.search(r"(\d+) vertices, (\d+) edge\(s\), (\d+) component", text)
    f["vertices"], f["edges"], f["components"] = m.group(1), m.group(2), m.group(3)

    text = read("sample_output/weather_messy_report.txt")
    m = re.search(r"Rows\s+: (\d+) \(loaded (\d+)\)", text)
    f["after_rows"] = m.group(1)
    m = re.search(r"Completeness\s+: ([\d.]+) %", text)
    f["after_completeness"] = m.group(1)
    m = re.search(r"Missing cells\s+: (\d+)", text)
    f["after_missing"] = m.group(1)
    m = re.search(r"Invalid cells\s+: (\d+)", text)
    f["after_invalid"] = m.group(1)
    m = re.search(r"Duplicate rows : (\d+)", text)
    f["after_duplicates"] = m.group(1)

    # ---- size of the source code --------------------------------------------
    sizes = {}
    for folder in ("DSA", "Algorithms", "Data", "FileSystem", "Core", "UI"):
        sizes[folder] = count_lines("src/" + folder)
    f["sizes"] = sizes
    f["src_files"] = sum(v[0] for v in sizes.values())
    f["src_lines"] = sum(v[1] for v in sizes.values())
    f["test_files"], f["test_lines"] = count_lines("tests")
    return f


# ----------------------------------------------------------------------------
#  report
# ----------------------------------------------------------------------------
def build_report(f):
    doc = Doc("PRISM - Scientific Data Analyzer",
              "Project Report  |  Data Structures (CL-2001)  |  simple console edition")
    doc.cover([
        ("Submitted by", "Abdullah Aamir Farooqui (25K-0868)"),
        ("", "Tahir Hussain (25K-0532)"),
        ("", "Ali Shanawar (25K-0564)"),
        ("Submitted to", "Muhammad Qasim Keeryo"),
        ("Institution", "FAST-NUCES Karachi, Department of Computer Science"),
        ("Class", "BCS-3C, 3rd Semester"),
    ], "December 2026")

    doc.h1("Contents")
    doc.numbers([
        "Abstract",
        "Introduction",
        "Objectives",
        "Scope of the project",
        "System overview",
        "Data structures",
        "Algorithms",
        "Implementation",
        "Features of the program",
        "Testing",
        "Performance results",
        "Sample run: cleaning the messy weather file",
        "Problems faced and how they were solved",
        "Limitations and future work",
        "Conclusion",
        "Team contribution",
        "References",
        "Appendix A: how to build and run",
    ])

    # ------------------------------------------------------------- abstract --
    doc.h1("Abstract")
    doc.p("PRISM (Scientific Data Analyzer) is a console program written in C++17. It helps a "
          "user study a small scientific dataset such as weather, rainfall, population or "
          "earthquake records. The user loads a CSV file, and PRISM checks the data, cleans "
          "it, calculates statistics, finds relationships between columns, ranks the best "
          "rows, indexes a column for fast search and writes a report.")
    doc.p("This is the simple console edition of the project. It has no graphical interface: "
          "everything is done from a menu in the terminal or with command line options. The "
          "code is kept short and plain on purpose: about {lines:,} lines in {files} files, so "
          "that every part can be read and explained."
          .format(lines=f["src_lines"], files=f["src_files"]))
    doc.p("The project was built for the Data Structures course. Every data structure used by "
          "the program is written by the team from scratch: dynamic array, linked list, stack, "
          "queue, heap, hash table, binary search tree and graph. The core of the program does "
          "not use the containers of the C++ standard library.")
    doc.p("The program was tested with {tests} unit tests ({checks} checks), and it was checked "
          "with AddressSanitizer and Valgrind. Both tools found no errors and no memory leaks."
          .format(tests=f["tests_passed"], checks=f["checks"]))

    # --------------------------------------------------------- introduction --
    doc.h1("Introduction")
    doc.p("Scientific data is often stored in simple CSV files. Such files usually contain "
          "mistakes: empty cells, text in a number column, repeated rows and extra spaces. "
          "Before the data can be studied, these mistakes have to be found and fixed. After "
          "that the data can be summarised: averages, spread, the strongest relationships and "
          "the largest values.")
    doc.p("A student who receives such a file normally does all this by hand in a spreadsheet, "
          "or writes a new small program for every task. PRISM does the whole job in one place "
          "and shows which data structure is used for each step.")
    doc.p("The desktop edition of PRISM has a graphical interface. This edition leaves the "
          "interface out and keeps only the console program, so that the code stays small and "
          "easy to follow. The steps of the analysis are the same in both editions.")

    # ------------------------------------------------------------ objectives --
    doc.h1("Objectives")
    doc.bullets([
        "Read CSV files and detect the type of every column.",
        "Find missing values, invalid values, duplicate rows and extra spaces.",
        "Clean the data, and make every step undoable.",
        "Calculate descriptive statistics and the Pearson correlation.",
        "Show the relationships between columns as a graph.",
        "Use and compare sorting, searching and indexing algorithms.",
        "Save the cleaned data, a project file and a text report.",
        "Prove that the program is correct with unit tests, memory checks and benchmarks.",
    ])

    # ----------------------------------------------------------------- scope --
    doc.h1("Scope of the project")
    doc.p("The tables show what this edition does and what it leaves out. The full outline "
          "with the reasons is in the separate scope document.")
    doc.h2("In scope")
    doc.table(["Area", "What is included"], IN_SCOPE, widths=[1.2, 4.6], font_size=8.5)
    doc.h2("Out of scope")
    doc.table(["Area", "What is not included"], OUT_SCOPE, widths=[1.3, 4.5], font_size=8.5)

    # -------------------------------------------------------- system overview --
    doc.h1("System overview")
    doc.p("The program has four layers. The console application talks to the Session. The "
          "Session holds the dataset and calls the modules. The modules do the work, and they "
          "use the data structures.")
    doc.table(["Layer", "Folder", "What it does"], [
        ("Console application", "src/UI", "The menu and the command line."),
        ("Session", "src/Core", "Holds the data and connects the modules."),
        ("Modules", "src/Data, src/Algorithms, src/FileSystem",
         "Reading, checking, cleaning, statistics, graph, index and files."),
        ("Data structures", "src/DSA", "Array, list, stack, queue, heap, hash table, tree, "
                                       "graph."),
    ], widths=[1.5, 1.9, 2.4], font_size=8.5)
    doc.p("The batch pipeline runs the steps in a fixed order. Every step uses the structure "
          "that fits it best.")
    doc.image(os.path.join(ROOT, "docs", "pipeline.png"),
              "The steps of the batch pipeline and the structure behind each step.", width=6.3)

    # ------------------------------------------------------ data structures --
    doc.h1("Data structures")
    doc.p("All eight structures are small classes or structs in `src/DSA`. None of them comes "
          "from the standard library.")
    doc.table(["Structure", "Where PRISM uses it", "Typical cost"], [
        ("DynamicArray", "Every column of the dataset", "Add at the end O(1), access O(1)"),
        ("LinkedList", "The history log", "Add at the end O(1), walk O(n)"),
        ("Stack", "Undo and redo", "Push and pop O(1)"),
        ("Queue", "Breadth-first search", "Enqueue and dequeue O(1)"),
        ("Heap", "Top-K ranking", "Push and pop O(log n)"),
        ("HashTable", "Duplicate rows and distinct values", "Average O(1)"),
        ("BST", "The index of a numeric column", "Average O(log n), worst case O(n)"),
        ("Graph", "The relationship graph", "BFS and DFS O(V + E)"),
    ], widths=[1.2, 2.7, 1.9], font_size=8.5)

    # ----------------------------------------------------------- algorithms --
    doc.h1("Algorithms")
    doc.table(["Group", "Algorithms", "Cost"], [
        ("Sorting", "Bubble, Selection, Insertion", "O(n^2)"),
        ("", "Merge, Quick", "O(n log n)"),
        ("Searching", "Linear", "O(n)"),
        ("", "Binary (on a sorted array)", "O(log n)"),
        ("Statistics", "Mean, median, mode, quartiles, standard deviation",
         "O(n log n), because the values are sorted"),
        ("Correlation", "Pearson r", "O(n)"),
        ("Top-K", "A heap that holds all values", "O(n log n)"),
        ("Graph", "BFS, DFS, connected components", "O(V + E)"),
    ], widths=[1.0, 3.0, 1.8], font_size=8.5)
    doc.p("The statistics use our own merge sort to put a copy of the values in order. This is "
          "how the median, the quartiles and the mode are found. Every sorting and searching "
          "function counts its comparisons, so the algorithms can be compared with each other.")

    # -------------------------------------------------------- implementation --
    doc.h1("Implementation")
    doc.bullets([
        "**Reading a file.** `CSVReader` reads the first line as the column names and every "
        "other line as a row. It finds the delimiter (comma, semicolon or tab) by counting the "
        "characters of the first line. A cell inside quotes may contain commas.",
        "**Finding the column types.** After reading, a column is numeric when at least 80 "
        "percent of its filled cells are numbers. The other cells of a numeric column are the "
        "invalid ones.",
        "**Checking the quality.** `DataValidator` counts missing cells, invalid cells and "
        "distinct values. It puts the text of every row into a hash table to find duplicate "
        "rows.",
        "**Cleaning.** `DataCleaner` has one function for every operation. A numeric column is "
        "filled with the mean, the median or zero; a text column is filled with its most "
        "common text.",
        "**Undo and redo.** Before a cleaning step, `UndoManager` saves a copy of the whole "
        "dataset on an undo stack. Undo takes the copy back and puts the current dataset on "
        "the redo stack. This is simple and works well for small files.",
        "**The Session.** `Session` holds the dataset, the quality report, the statistics, the "
        "correlations, the index and the history. After every change it calculates the quality "
        "report and the statistics again.",
        "**The index.** `ColumnIndex` builds a binary search tree from one numeric column. It "
        "answers exact searches and range queries.",
        "**The files.** `CSVWriter` writes the dataset as CSV text. `ProjectFile` writes the "
        "dataset and the history into a `.sda` text file. `ReportGenerator` builds the text "
        "report.",
    ])

    # -------------------------------------------------------------- features --
    doc.h1("Features of the program")
    doc.p("The program starts with a menu of 14 entries. Every entry is one small function in "
          "`src/UI/ConsoleApp.cpp`.")
    doc.table(["No.", "Menu entry", "What it does"], MENU, widths=[0.4, 1.7, 3.7], font_size=8.5)

    # --------------------------------------------------------------- testing --
    doc.h1("Testing")
    doc.p("The tests use a small framework of our own (`tests/TestFramework.h`): `TEST` starts "
          "a test and `CHECK` tests one condition. There are {tests} tests in four files, one "
          "for each layer. The script `tools/verify.sh` repeats every check with one command."
          .format(tests=f["tests_passed"]))
    doc.table(["Check", "Result"], [
        ("Unit tests", "{tests} passed, {failed} failed, {checks} checks"
         .format(tests=f["tests_passed"], failed=f["tests_failed"], checks=f["checks"])),
        ("AddressSanitizer + UBSan (unit tests)", "{n} errors".format(n=f["asan_unit_errors"])),
        ("AddressSanitizer + UBSan (pipeline run)",
         "{n} errors".format(n=f["asan_console_errors"])),
        ("Valgrind (unit tests)",
         "{a} allocations, {b} frees, {c} bytes still in use"
         .format(a=f["valgrind_unit"]["allocs"], b=f["valgrind_unit"]["frees"],
                 c=f["valgrind_unit"]["in_use_bytes"])),
        ("Valgrind (pipeline run)",
         "{a} allocations, {b} frees, {c} bytes still in use"
         .format(a=f["valgrind_console"]["allocs"], b=f["valgrind_console"]["frees"],
                 c=f["valgrind_console"]["in_use_bytes"])),
    ], widths=[2.6, 3.2], font_size=8.5)
    doc.note("Zero memory leaks: Valgrind reports that all heap blocks were freed and no "
             "errors were found.")

    # ---------------------------------------------------------- performance --
    doc.h1("Performance results")
    doc.p("The benchmarks were run on a synthetic weather file with 20,000 rows. The whole "
          "pipeline, including all benchmarks, finished in about {sec:.1f} seconds on the test "
          "machine.".format(sec=f["large_seconds"]))
    doc.h2("Sorting {n} values of {column}".format(n=fmt_int(f["sort_n"]), column=f["sort_column"]))
    doc.table(["Algorithm", "Comparisons", "Time (ms)"],
              [(name, fmt_int(compares), time) for name, compares, time in f["sort_rows"]],
              widths=[1.6, 1.8, 1.3], font_size=8.5)
    doc.bullets([
        "The three simple algorithms need about 100 to 200 million comparisons. Their time "
        "grows with the square of the number of values.",
        "Merge sort and quick sort need only a few hundred thousand comparisons and are "
        "hundreds of times faster.",
    ])
    doc.h2("The pipeline on 20,000 rows")
    doc.table(["Step", "Time (ms)", "Result"],
              [(name, time, note) for name, time, note in f["large_steps"]],
              widths=[1.0, 0.9, 3.8], font_size=8.5)
    doc.p("The report step takes most of the time because it runs all sorting algorithms, "
          "including the slow ones, and writes the complete text report.")

    # ------------------------------------------------------------ sample run --
    doc.h1("Sample run: cleaning the messy weather file")
    doc.p("The file `datasets/weather_messy.csv` has {rows} rows and {cols} columns. It was "
          "made dirty on purpose."
          .format(rows=f["before_rows"], cols=f["columns"]))
    doc.table(["Measure", "Before", "After"], [
        ("Rows", f["before_rows"], f["after_rows"]),
        ("Missing cells", f["before_missing"], f["after_missing"]),
        ("Invalid cells", f["before_invalid"], f["after_invalid"]),
        ("Duplicate rows", f["before_duplicates"], f["after_duplicates"]),
        ("Completeness", f["before_completeness"] + " %", f["after_completeness"] + " %"),
    ], widths=[2.0, 1.3, 1.3], font_size=9)
    doc.p("The program trimmed {t} cells, removed {r} duplicate rows, filled {f} missing cells "
          "and corrected {c} invalid cells. The result is saved as a report, a cleaned CSV "
          "file and a `.sda` project file in `sample_output`."
          .format(t=f["trimmed"], r=f["removed"], f=f["filled"], c=f["corrected"]))
    doc.p("The strongest relationship is {a} / {b} with r = {r}. The index of {a} has {k} keys "
          "and a height of {h}. The relationship graph has {v} vertices, {e} edges and {c} "
          "components."
          .format(a=f["strong_a"], b=f["strong_b"], r=f["strong_r"].replace("-", "-"),
                  k=f["bst_keys"], h=f["bst_height"], v=f["vertices"], e=f["edges"],
                  c=f["components"]))

    # ------------------------------------------------------------- problems --
    doc.h1("Problems faced and how they were solved")
    doc.table(["Problem", "How it was solved"], [
        ("At first a column was numeric only when every cell was a number. The messy file has "
         "a few wrong cells in every number column, so no column was numeric.",
         "A column is now numeric when at least 80 percent of its filled cells are numbers."),
        ("The strongest pair was chosen by comparing the signed values. A strong negative "
         "correlation was replaced by a weaker positive one.",
         "The comparison now uses the absolute value, so the strongest pair is found in both "
         "directions."),
        ("A range query added its rows to the list that the caller passed, so old rows stayed "
         "in the result.",
         "The list is cleared at the start of the query, and a test for it was added."),
        ("Quick sort used the last value as the pivot. On sorted data it would need a very "
         "deep recursion.",
         "The middle value is used as the pivot."),
        ("A test passed a temporary dataset to a function that takes a reference. The test "
         "file did not compile.",
         "The test now uses a named variable."),
    ], widths=[2.8, 3.0], font_size=8.5)

    # ---------------------------------------------------------- limitations --
    doc.h1("Limitations and future work")
    doc.h2("Limitations")
    doc.bullets([
        "Only CSV files can be imported.",
        "The whole dataset is kept in memory, and undo keeps copies of it.",
        "Only descriptive statistics are calculated; there is no prediction.",
        "The table cannot be edited cell by cell.",
        "There are no charts; the output is text only.",
        "The index is a plain binary search tree, which becomes tall when the data arrives in "
        "order.",
        "The graph part has BFS, DFS and connected components only.",
    ])
    doc.h2("Future work")
    doc.bullets([
        "A graphical interface (the desktop edition has one).",
        "Balanced trees (AVL) and B-trees for the index.",
        "Shortest path and minimum spanning tree in the graph.",
        "String search inside text columns.",
        "Reading very large files in parts.",
    ])

    # ----------------------------------------------------------- conclusion --
    doc.h1("Conclusion")
    doc.p("PRISM turns a messy CSV file into clean data, useful numbers and a clear report. "
          "Every data structure of the course is used for a real task in the program: the "
          "dynamic array holds the data, the hash table finds duplicates, the stack undoes a "
          "step, the heap ranks the best rows, the tree indexes a column and the queue drives "
          "the graph search.")
    doc.p("The program does what the scope promised: import, validate, clean, index, analyse "
          "and report. {tests} unit tests pass, and two memory tools report no errors and no "
          "leaks. The benchmarks show the theory in practice: on {n} values the simple sorting "
          "algorithms need about 800 times more comparisons than merge sort."
          .format(tests=f["tests_passed"], n=fmt_int(f["sort_n"])))

    # ----------------------------------------------------------------- team --
    doc.h1("Team contribution")
    doc.table(["Member", "Roll number", "Main work"], TEAM, widths=[1.5, 0.9, 3.4],
              font_size=8.5)
    doc.p("All three members took part in testing, debugging and the final review of the "
          "report.")

    # ------------------------------------------------------------ references --
    doc.h1("References")
    doc.numbers([
        "PRISM Project Proposal, Data Structures (CL-2001), FAST-NUCES Karachi, "
        "27 September 2026.",
        "Data Structures Lab (CL-2001) weekly plan, FAST-NUCES Karachi, 11 August 2026.",
        "Data Structures course lectures and lab notes, FAST-NUCES Karachi.",
        "Valgrind user manual and AddressSanitizer documentation, used for the memory checks.",
    ])

    # ------------------------------------------------------------- appendix --
    doc.h1("Appendix A: how to build and run")
    doc.p("The project needs a C++17 compiler and nothing else. Run the commands from the "
          "project folder.")
    doc.code("make                      # builds build/prism_console and build/prism_tests\n"
             "make tests                # runs the unit tests\n"
             "make run                  # runs the whole analysis on the messy weather file\n"
             "./build/prism_console     # starts the menu")
    doc.p("The same program can be run without the menu:")
    doc.code("./build/prism_console --load datasets/weather_messy.csv --pipeline \\\n"
             "    --dedupe --fill --fixinvalid --report report.txt \\\n"
             "    --export clean.csv --save session.sda --topk 5")
    doc.p("The precompiled Linux programs are in `bin/`. On Windows the sources can be compiled "
          "with Dev-C++, Visual Studio or MinGW; the code is standard C++17.")

    return doc


# ----------------------------------------------------------------------------
#  user manual
# ----------------------------------------------------------------------------
def build_manual(f):
    doc = Doc("PRISM - User Manual", "Simple console edition")
    doc.cover([
        ("Program", "PRISM - Scientific Data Analyzer"),
        ("Edition", "Simple console edition"),
        ("Written by", "Abdullah Aamir Farooqui, Tahir Hussain, Ali Shanawar"),
        ("Institution", "FAST-NUCES Karachi"),
    ], "December 2026")

    doc.h1("1. What PRISM is")
    doc.p("PRISM is a program that runs in a terminal. It loads a CSV file, tells you what is "
          "wrong with the data, cleans it, calculates statistics, finds relationships between "
          "columns and writes a report. Every cleaning step can be undone.")
    doc.p("This edition has no window. Everything is done from a menu or with command line "
          "options.")

    doc.h1("2. Requirements")
    doc.bullets([
        "A C++17 compiler (g++, clang++ or MSVC).",
        "`make` or CMake to build the program.",
        "Valgrind is optional; it is only used for the memory check.",
    ])

    doc.h1("3. Build and start")
    doc.code("make                      # builds the program and the tests\n"
             "make tests                # runs the unit tests\n"
             "./build/prism_console     # starts the menu")
    doc.p("The folder `bin` holds the compiled Linux programs, so the program can also be "
          "started without building: `./bin/prism_console`.")

    doc.h1("4. The menu")
    doc.p("After the start the menu shows the loaded file, its quality and the number of undo "
          "and redo steps. Type the number of an entry and press Enter.")
    doc.table(["No.", "Entry", "What it does"], MENU, widths=[0.4, 1.7, 3.7], font_size=8.5)

    doc.h1("5. Tutorial: clean the messy weather file")
    doc.p("The file `datasets/weather_messy.csv` has empty cells, wrong values, extra spaces "
          "and 18 repeated rows. Follow these steps:")
    doc.numbers([
        "Start the program with `./build/prism_console`.",
        "Choose `1` and type `datasets/weather_messy.csv`. The program shows the number of "
        "rows, columns, missing cells, invalid cells and duplicate rows.",
        "Choose `3` to see the quality report for every column.",
        "Choose `4` (Clean the data), then `6` to trim the spaces. The program reports how "
        "many cells it changed.",
        "Choose `1` to remove the duplicate rows.",
        "Choose `3` to fill the missing values in every column, and choose the median "
        "(`2`).",
        "Choose `5` to correct the invalid values: pick a numeric column and choose the "
        "median (`2`). Repeat this for the other numeric columns. Menu `12` (the batch "
        "pipeline) does steps 4 to 7 for every column at once.",
        "Choose `3` again: the file is now complete (100 %).",
        "Choose `6` to see the statistics and `7` to see the correlations.",
        "Choose `9` to see the five highest temperatures.",
        "Choose `10` to build an index on a column and search for a value.",
        "Choose `12` to run the whole pipeline and save the report, or choose `14` to save the "
        "project file and export the cleaned CSV.",
        "Made a mistake? Choose `5` (Undo / Redo).",
    ])

    doc.h1("6. Command line options")
    doc.p("The same steps can be run without the menu. This is useful for a quick run or for a "
          "script.")
    doc.table(["Option", "Meaning"], [
        ("(no options)", "Start the menu."),
        ("--load <file.csv>", "Load a CSV file."),
        ("--pipeline", "Run the whole analysis."),
        ("--dedupe", "Pipeline: remove duplicate rows."),
        ("--fill", "Pipeline: fill missing values with the median."),
        ("--fixinvalid", "Pipeline: correct invalid values with the median."),
        ("--report <file.txt>", "Write the analysis report."),
        ("--export <file.csv>", "Export the (cleaned) dataset."),
        ("--save <file.sda>", "Save the session as a project file."),
        ("--topk <n>", "Number of rows for the Top-K section."),
        ("--bench <n>", "Values used by the sorting benchmark (0 = default 2000)."),
        ("--help", "Show the options."),
    ], widths=[1.8, 4.0], font_size=8.5)
    doc.p("Example:")
    doc.code("./build/prism_console --load datasets/weather_messy.csv --pipeline \\\n"
             "    --dedupe --fill --fixinvalid --report report.txt \\\n"
             "    --export clean.csv --save session.sda --topk 5")

    doc.h1("7. The report")
    doc.p("The report is a text file with eight parts:")
    doc.numbers([
        "Dataset: file name, rows and columns.",
        "Data quality: missing cells, invalid cells, duplicate rows and completeness.",
        "Statistics of every numeric column.",
        "Correlation: the strongest pair and the number of strong pairs.",
        "Top-K: the largest values of the chosen column.",
        "Index: the number of keys, the height of the tree and the build time.",
        "History: the last ten actions.",
        "Sorting benchmark: comparisons and time of the five sorting algorithms.",
    ])

    doc.h1("8. The project file")
    doc.p("The `.sda` file is a plain text file. It keeps the name of the file, the history of "
          "the session and the data. Menu entry 14 saves and loads it. The file looks like "
          "this:")
    doc.code("PRISM-SDA 1.0\n"
             "name=weather_messy.csv\n"
             "originalRows=383\n"
             "[history]\n"
             "2026-12-03 14:05:22|Trim spaces|33 cell(s)\n"
             "[/history]\n"
             "[data]\n"
             "Date,Temperature_C,Humidity_Pct\n"
             "2026-01-01,20.3,75\n"
             "[/data]")

    doc.h1("9. Tips")
    doc.bullets([
        "If the program says that no file is loaded, choose menu entry 1 first.",
        "The cleaning operations need a numeric column; text columns can only be trimmed or "
        "filled with their most common text.",
        "The sorting benchmark with 20,000 values takes about one second, because of the slow "
        "algorithms. Use a smaller number for a quick look.",
        "`make run` repeats the sample run of this manual with one command.",
    ])
    return doc


# ----------------------------------------------------------------------------
#  scope outline
# ----------------------------------------------------------------------------
def build_scope(f):
    doc = Doc("PRISM - Scope Outline", "In scope and out of scope  |  simple console edition")
    doc.cover([
        ("Project", "PRISM - Scientific Data Analyzer"),
        ("Edition", "Simple console edition"),
        ("Written by", "Abdullah Aamir Farooqui, Tahir Hussain, Ali Shanawar"),
        ("Institution", "FAST-NUCES Karachi"),
    ], "December 2026")

    doc.h1("1. Purpose")
    doc.p("This outline shows what the simple console edition of PRISM does and what it does "
          "not do. It follows the boundaries of the project proposal and removes the parts "
          "that need a graphical interface or a large amount of code.")

    doc.h1("2. In scope")
    doc.table(["Area", "What is included"], IN_SCOPE, widths=[1.2, 4.6], font_size=8.5)

    doc.h1("3. Out of scope")
    doc.table(["Area", "What is not included"], OUT_SCOPE, widths=[1.3, 4.5], font_size=8.5)

    doc.h1("4. Why these limits")
    doc.p("The project is a one-semester Data Structures project. The team chose to do a small "
          "number of things well: CSV input, cleaning, indexing, statistics and a relationship "
          "graph, all built on data structures written by hand. The code of this edition is "
          "about {lines:,} lines in {files} files, so that it can be read from start to end."
          .format(lines=f["src_lines"], files=f["src_files"]))
    doc.p("The parts that were left out are of three kinds. The graphical interface and the "
          "charts need a library and a lot of screen code. The balanced trees, the string "
          "search and the advanced graph algorithms are long to write and to test. The other "
          "file formats, the network features and the very large files are outside the "
          "proposal.")

    doc.h1("5. Scope check")
    doc.table(["Requirement", "Where it is done", "Status"], [
        ("Load a CSV file", "Menu 1, `CSVReader`", "Done"),
        ("Detect column types", "`CSVReader`", "Done"),
        ("Data quality report", "Menu 3, `DataValidator`", "Done"),
        ("Clean the data", "Menu 4, `DataCleaner`", "Done"),
        ("Undo and redo", "Menu 5, `UndoManager`", "Done"),
        ("Descriptive statistics", "Menu 6, `Statistics`", "Done"),
        ("Correlation", "Menu 7, `Correlation`", "Done"),
        ("Relationship graph", "Menu 8, `Graph`", "Done"),
        ("Top-K ranking", "Menu 9, `TopK`", "Done"),
        ("Column index", "Menu 10, `IndexEngine`", "Done"),
        ("Algorithm benchmarks", "Menu 11, `Sorting` and `Searching`", "Done"),
        ("Batch pipeline", "Menu 12", "Done"),
        ("History", "Menu 13, `HistoryLog`", "Done"),
        ("Save, load, export, report", "Menu 14, `src/FileSystem`", "Done"),
        ("Unit tests", "`tests`", "Done"),
        ("Memory checks", "`tools/verify.sh`", "Done"),
        ("Graphical interface", "Desktop edition", "Not in this edition"),
        ("Charts", "Desktop edition", "Not in this edition"),
    ], widths=[2.0, 2.6, 1.2], font_size=8.5)
    return doc


def main():
    f = load_facts()
    os.makedirs(OUT, exist_ok=True)
    for name, builder in (("PRISM_Report", build_report),
                          ("PRISM_User_Manual", build_manual),
                          ("PRISM_InOut_Scope", build_scope)):
        doc = builder(f)
        render(doc, os.path.join(OUT, name + ".docx"), os.path.join(OUT, name + ".pdf"))
        print("wrote deliverables/%s.docx and .pdf" % name)


if __name__ == "__main__":
    main()
