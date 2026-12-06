// main.cpp
// Runs every test and prints a summary.
#include "TestFramework.h"
#include <string>

int main() {
    int passed = 0;
    for (int i = 0; i < testCount(); i++) {
        int failuresBefore = failureCount();
        testList()[i].run();
        bool ok = failureCount() == failuresBefore;
        if (ok) passed++;
        std::cout << (ok ? "  [ OK ] " : "  [FAIL] ") << testList()[i].name << "\n";
    }
    std::cout << std::string(60, '-') << "\n";
    std::cout << passed << " test(s) passed, " << failureCount() << " failed, "
              << checkCount() << " check(s) executed\n";
    return failureCount() == 0 ? 0 : 1;
}
