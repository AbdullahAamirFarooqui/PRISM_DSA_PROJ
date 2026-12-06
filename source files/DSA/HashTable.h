// HashTable.h
// A hash table with separate chaining. The key is a text, the value is a number.
#pragma once
#include <string>

class HashTable {
public:
    struct Entry {
        std::string key;
        int value;
        Entry* next;
        Entry(const std::string& k, int v) : key(k), value(v), next(0) {}
    };

private:
    Entry** buckets;
    int bucketCount;
    int size;

    // Adds up the character codes of the key and keeps the result inside the table.
    int hashKey(const std::string& key) const {
        int h = 0;
        for (size_t i = 0; i < key.size(); i++)
            h = (h * 31 + (unsigned char)key[i]) % bucketCount;
        return h;
    }

public:
    HashTable(int numberOfBuckets = 101) : bucketCount(numberOfBuckets), size(0) {
        buckets = new Entry*[bucketCount];
        for (int i = 0; i < bucketCount; i++) buckets[i] = 0;
    }

    ~HashTable() {
        for (int i = 0; i < bucketCount; i++) {
            Entry* entry = buckets[i];
            while (entry != 0) {
                Entry* next = entry->next;
                delete entry;
                entry = next;
            }
        }
        delete[] buckets;
    }

    // Returns the place of the key's value, or 0 when the key is not in the table.
    int* find(const std::string& key) {
        Entry* entry = buckets[hashKey(key)];
        while (entry != 0) {
            if (entry->key == key) return &entry->value;
            entry = entry->next;
        }
        return 0;
    }

    // Adds the key with the value 0 when it is new, and returns its value.
    int& getOrInsert(const std::string& key) {
        int index = hashKey(key);
        Entry* entry = buckets[index];
        while (entry != 0) {
            if (entry->key == key) return entry->value;
            entry = entry->next;
        }
        Entry* fresh = new Entry(key, 0);
        fresh->next = buckets[index];
        buckets[index] = fresh;
        size++;
        return fresh->value;
    }

    int getSize() const { return size; }
    int getBucketCount() const { return bucketCount; }

    // Counts the keys that share a bucket with another key.
    int countCollisions() const {
        int collisions = 0;
        for (int i = 0; i < bucketCount; i++) {
            int inBucket = 0;
            Entry* entry = buckets[i];
            while (entry != 0) {
                inBucket++;
                entry = entry->next;
            }
            if (inBucket > 1) collisions += inBucket - 1;
        }
        return collisions;
    }
};
