# =============================================================================
#  PRISM - Scientific Data Analyzer (simple console edition)
#  CMake build for the console application and the unit tests.
#
#      cmake -S . -B build/cmake
#      cmake --build build/cmake -j
#      ctest --test-dir build/cmake --output-on-failure
# =============================================================================
cmake_minimum_required(VERSION 3.10)
project(PRISM LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# ---- Core library: no STL containers, no external libraries -------------------
file(GLOB PRISM_CORE_SRC
    src/Core/*.cpp src/Data/*.cpp src/Algorithms/*.cpp src/FileSystem/*.cpp)
add_library(prism_core STATIC ${PRISM_CORE_SRC})
target_include_directories(prism_core PUBLIC src)
target_compile_options(prism_core PRIVATE -Wall -Wextra)

# ---- Console application -------------------------------------------------------
add_executable(prism_console src/UI/ConsoleApp.cpp)
target_link_libraries(prism_console PRIVATE prism_core)
target_compile_options(prism_console PRIVATE -Wall -Wextra)

# ---- Unit tests ----------------------------------------------------------------
file(GLOB PRISM_TEST_SRC tests/*.cpp)
add_executable(prism_tests ${PRISM_TEST_SRC})
target_link_libraries(prism_tests PRIVATE prism_core)
target_compile_options(prism_tests PRIVATE -Wall -Wextra)
enable_testing()
add_test(NAME prism_unit_tests COMMAND prism_tests)
