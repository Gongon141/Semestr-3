#pragma once

#include "Serialization.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <random>
#include <string>

using namespace std;

// У каждого ключа два возможных места, по одному в каждом массиве.
class CuckooHash {
private:
    struct Entry {
        string key;
        int value = 0;
        bool occupied = false;
    };

    unique_ptr<Entry[]> left;
    unique_ptr<Entry[]> right;
    size_t capacity = 0;
    size_t count = 0;
    size_t comparisons = 0;
    size_t rebuildCount = 0;
    uint64_t leftSeed = 0;
    uint64_t rightSeed = 0;
    mt19937_64 random{2026};

    void reset(size_t slots);
    Entry& slotFor(const string& key, bool useLeft);
    Entry* find(const string& key);
    bool place(Entry& item);
    void rebuild(Entry remaining, size_t slots);

public:
    explicit CuckooHash(size_t slots = 8);

    int* get(const string& key);
    void set(const string& key, int value);
    bool remove(const string& key);

    bool save(ostream& output, Format format) const;
    bool load(istream& input, Format format);

    size_t size() const {
        return count;
    }

    size_t checks() const {
        return comparisons;
    }

    size_t rebuilds() const {
        return rebuildCount;
    }

    void resetChecks() {
        comparisons = 0;
    }
};
