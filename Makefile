# =============================================================================
#  PRISM - Scientific Data Analyzer (simple console edition)
#  Plain make build. A C++17 compiler is enough; no library is needed.
#
#      make            build the console app and the unit tests
#      make tests      build and run the unit tests
#      make console    build only build/prism_console
#      make asan       build and run the tests with AddressSanitizer + UBSan
#      make valgrind   run the tests under Valgrind (leak check)
#      make run        run the whole pipeline on the messy weather dataset
#      make clean      remove the build folder
# =============================================================================
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -O2
BUILD    := build

CORE_SRC := $(wildcard src/Core/*.cpp) $(wildcard src/Data/*.cpp) \
            $(wildcard src/Algorithms/*.cpp) $(wildcard src/FileSystem/*.cpp)
TEST_SRC := $(CORE_SRC) $(wildcard tests/*.cpp)

.PHONY: all console tests asan valgrind run clean

all: console tests

console: $(BUILD)/prism_console

$(BUILD)/prism_console: $(CORE_SRC) src/UI/ConsoleApp.cpp
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) $(CORE_SRC) src/UI/ConsoleApp.cpp -o $@

tests: $(BUILD)/prism_tests
	./$(BUILD)/prism_tests

$(BUILD)/prism_tests: $(TEST_SRC)
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) $(TEST_SRC) -o $@

asan:
	@mkdir -p $(BUILD)/asan
	$(CXX) -std=c++17 -Wall -Wextra -O1 -g -fsanitize=address,undefined \
	    -fno-omit-frame-pointer $(TEST_SRC) -o $(BUILD)/asan/prism_tests_asan
	./$(BUILD)/asan/prism_tests_asan

valgrind: $(BUILD)/prism_tests
	valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes \
	    --error-exitcode=99 ./$(BUILD)/prism_tests

run: console
	./$(BUILD)/prism_console --load datasets/weather_messy.csv --pipeline --dedupe --fill --fixinvalid \
	    --report sample_output/weather_messy_report.txt \
	    --export sample_output/weather_messy_cleaned.csv \
	    --save sample_output/weather_messy.sda --topk 5

clean:
	rm -rf $(BUILD)
