// Utils.cpp
// The code behind Utils.h.
#include "Utils.h"
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <chrono>

std::string trim(const std::string& text) {
    int first = 0;
    int last = (int)text.size() - 1;
    while (first <= last && (text[first] == ' ' || text[first] == '\t' || text[first] == '\r'))
        first++;
    while (last >= first && (text[last] == ' ' || text[last] == '\t' || text[last] == '\r'))
        last--;
    if (first > last) return "";
    return text.substr(first, last - first + 1);
}

bool toDouble(const std::string& text, double& value) {
    std::string t = trim(text);
    if (t.empty()) return false;

    // Only these characters may appear in a number. This keeps out texts
    // such as "abc", "N/A" or "nan".
    for (size_t i = 0; i < t.size(); i++) {
        char c = t[i];
        bool allowed = (c >= '0' && c <= '9') || c == '.' || c == '-' || c == '+' ||
                       c == 'e' || c == 'E';
        if (!allowed) return false;
    }

    char* end = 0;
    value = strtod(t.c_str(), &end);
    return end != t.c_str() && *end == '\0';
}

bool isNumber(const std::string& text) {
    double value = 0;
    return toDouble(text, value);
}

std::string toString(double value, int decimals) {
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "%.*f", decimals, value);
    return std::string(buffer);
}

std::string currentTime() {
    time_t now = time(0);
    tm* local = localtime(&now);
    char buffer[32];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", local);
    return std::string(buffer);
}

double nowMs() {
    using namespace std::chrono;
    return duration_cast<microseconds>(steady_clock::now().time_since_epoch()).count() / 1000.0;
}

std::string baseName(const std::string& path) {
    size_t slash = path.find_last_of("/\\");
    if (slash == std::string::npos) return path;
    return path.substr(slash + 1);
}
