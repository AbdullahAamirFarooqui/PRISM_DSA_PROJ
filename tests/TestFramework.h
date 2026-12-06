// TestFramework.h
// A very small test framework. TEST starts a test, CHECK tests one condition.
#pragma once
#include <iostream>

struct TestCase {
    const char* name;
    void (*run)();
};

const int MAX_TESTS = 256;

inline TestCase* testList() {
    static TestCase tests[MAX_TESTS];
    return tests;
}

inline int& testCount() { static int count = 0; return count; }
inline int& checkCount() { static int count = 0; return count; }
inline int& failureCount() { static int count = 0; return count; }

// Puts a test into the list when the program starts.
struct TestRegistrar {
    TestRegistrar(const char* name, void (*run)()) {
        testList()[testCount()].name = name;
        testList()[testCount()].run = run;
        testCount()++;
    }
};

#define TEST(name)                                       \
    static void name();                                  \
    static TestRegistrar registrar_##name(#name, name);  \
    static void name()

#define CHECK(condition)                                                       \
    do {                                                                       \
        checkCount()++;                                                        \
        if (!(condition)) {                                                    \
            failureCount()++;                                                  \
            std::cout << "    FAILED in line " << __LINE__ << ": " << #condition << "\n"; \
        }                                                                      \
    } while (0)

#define CHECK_EQ(a, b) CHECK((a) == (b))
