// HistoryLog.h
// Keeps every action of the session in a linked list, in the order it happened.
#pragma once
#include <string>
#include "../Core/Utils.h"
#include "../DSA/DynamicArray.h"
#include "../DSA/LinkedList.h"

struct HistoryEntry {
    std::string time;
    std::string action;
    std::string detail;
};

class HistoryLog {
    LinkedList<HistoryEntry> entries;

public:
    // Adds an action with the current time.
    void add(const std::string& action, const std::string& detail) {
        HistoryEntry entry;
        entry.time = currentTime();
        entry.action = action;
        entry.detail = detail;
        entries.pushBack(entry);
    }

    // Adds an entry that was read from a project file.
    void addEntry(const HistoryEntry& entry) { entries.pushBack(entry); }

    int getSize() const { return entries.getSize(); }

    // Copies every entry into an array.
    DynamicArray<HistoryEntry> getAll() const {
        DynamicArray<HistoryEntry> all;
        LinkedList<HistoryEntry>::Node* node = entries.first();
        while (node != 0) {
            all.pushBack(node->value);
            node = node->next;
        }
        return all;
    }

    void clear() { entries.clear(); }
};
