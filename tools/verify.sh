#!/usr/bin/env bash
# =============================================================================
#  PRISM (simple edition) - verification script
#
#  Builds everything with C++17 and produces the evidence that the project
#  works and does not leak memory:
#
#      docs/logs/unit_tests.log                 unit tests (normal build)
#      docs/logs/asan_unit_tests.log            unit tests under AddressSanitizer + UBSan
#      docs/logs/valgrind_unit_tests.log        unit tests under Valgrind (leak check)
#      docs/logs/console_pipeline.log           full pipeline on the messy dataset
#      docs/logs/asan_console_pipeline.log      the same run under AddressSanitizer + UBSan
#      docs/logs/valgrind_console_pipeline.log  the same run under Valgrind
#      sample_output/                           report, cleaned CSV and .sda project
#
#  Usage:  tools/verify.sh            (from the project folder)
# =============================================================================
set -u
cd "$(dirname "$0")/.."

CXX=${CXX:-g++}
STD="-std=c++17"
WARN="-Wall -Wextra"
CORE="src/Core/*.cpp src/Data/*.cpp src/Algorithms/*.cpp src/FileSystem/*.cpp"
TESTS="$CORE tests/*.cpp"
CONSOLE="$CORE src/UI/ConsoleApp.cpp"
SAN="-fsanitize=address,undefined -fno-omit-frame-pointer -g -O1"
PIPELINE=(./build/prism_console --load datasets/weather_messy.csv --pipeline --dedupe --fill --fixinvalid
          --report sample_output/weather_messy_report.txt
          --export sample_output/weather_messy_cleaned.csv
          --save sample_output/weather_messy.sda --topk 5)

mkdir -p build/asan docs/logs sample_output
status=0
step() { printf '\n==== %s ====\n' "$1"; }

step "1/6  Build and run the unit tests"
$CXX $STD $WARN -O2 $TESTS -o build/prism_tests || status=1
./build/prism_tests > docs/logs/unit_tests.log 2>&1 || status=1
tail -n 3 docs/logs/unit_tests.log

step "2/6  Build and run the console application"
$CXX $STD $WARN -O2 $CONSOLE -o build/prism_console || status=1
"${PIPELINE[@]}" > docs/logs/console_pipeline.log 2>&1 || status=1
tail -n 4 docs/logs/console_pipeline.log

step "3/6  Unit tests under AddressSanitizer + UndefinedBehaviorSanitizer"
$CXX $STD $WARN $SAN $TESTS -o build/asan/prism_tests_asan || status=1
./build/asan/prism_tests_asan > docs/logs/asan_unit_tests.log 2>&1 || status=1
tail -n 3 docs/logs/asan_unit_tests.log
grep -c "ERROR: AddressSanitizer\|runtime error" docs/logs/asan_unit_tests.log > /dev/null && status=1

step "4/6  Pipeline under AddressSanitizer + UndefinedBehaviorSanitizer"
$CXX $STD $WARN $SAN $CONSOLE -o build/asan/prism_console_asan || status=1
./build/asan/prism_console_asan --load datasets/weather_messy.csv --pipeline \
    --report /tmp/prism_asan_report.txt --topk 5 \
    > docs/logs/asan_console_pipeline.log 2>&1 || status=1
grep -c "ERROR: AddressSanitizer\|runtime error" docs/logs/asan_console_pipeline.log > /dev/null && status=1
tail -n 2 docs/logs/asan_console_pipeline.log

step "5/6  Unit tests under Valgrind"
valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes \
    --error-exitcode=99 ./build/prism_tests > docs/logs/valgrind_unit_tests.log 2>&1 || status=1
grep -E "ERROR SUMMARY|definitely lost|indirectly lost|possibly lost|still reachable" \
    docs/logs/valgrind_unit_tests.log | head -n 6

step "6/6  Pipeline under Valgrind"
valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes \
    --error-exitcode=99 ./build/prism_console --load datasets/weather_messy.csv --pipeline \
    --report /tmp/prism_valgrind_report.txt --topk 5 \
    > docs/logs/valgrind_console_pipeline.log 2>&1 || status=1
grep -E "ERROR SUMMARY|definitely lost|indirectly lost|possibly lost|still reachable" \
    docs/logs/valgrind_console_pipeline.log | head -n 6

printf '\n==== result: %s ====\n' "$([ $status -eq 0 ] && echo 'ALL CHECKS PASSED' || echo 'SOMETHING FAILED')"
exit $status
