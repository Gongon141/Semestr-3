#include "CuckooHash.h"
#include "HashKey.h"

#include <utility>

using namespace std;

namespace {

constexpr int maxDisplacements = 64;
constexpr int attemptsBeforeGrowth = 3;

}

CuckooHash::CuckooHash(size_t slots) {
    if (slots == 0) {
        slots = 1;
    }
    reset(slots);
}

void CuckooHash::reset(size_t slots) {
    left = make_unique<Entry[]>(slots);
    right = make_unique<Entry[]>(slots);
    capacity = slots;
    leftSeed = random();
    rightSeed = random();
}

CuckooHash::Entry& CuckooHash::slotFor(const string& key, bool useLeft) {
    if (useLeft) {
        return left[hashKey(key, leftSeed) % capacity];
    }
    return right[hashKey(key, rightSeed) % capacity];
}

CuckooHash::Entry* CuckooHash::find(const string& key) {
    Entry& leftSlot = slotFor(key, true);
    if (leftSlot.occupied) {
        ++comparisons;
        if (leftSlot.key == key) {
            return &leftSlot;
        }
    }

    Entry& rightSlot = slotFor(key, false);
    if (rightSlot.occupied) {
        ++comparisons;
        if (rightSlot.key == key) {
            return &rightSlot;
        }
    }
    return nullptr;
}

int* CuckooHash::get(const string& key) {
    Entry* entry = find(key);
    if (entry == nullptr) {
        return nullptr;
    }
    return &entry->value;
}

bool CuckooHash::remove(const string& key) {
    Entry* entry = find(key);
    if (entry == nullptr) {
        return false;
    }

    *entry = Entry{};
    --count;
    return true;
}

void CuckooHash::set(const string& key, int value) {
    Entry* entry = find(key);
    if (entry != nullptr) {
        entry->value = value;
        return;
    }

    Entry item{key, value, true};
    ++count;
    if (count > capacity * 3 / 4) {
        rebuild(move(item), capacity * 2);
    } else if (!place(item)) {
        rebuild(move(item), capacity);
    }
}

// Если ячейка занята, в item остаётся вытесненный ключ.
// На следующем шаге он пробует своё место в противоположной таблице.
bool CuckooHash::place(Entry& item) {
    bool useLeft = true;
    for (int attempt = 0; attempt < maxDisplacements; ++attempt) {
        Entry& slot = slotFor(item.key, useLeft);
        swap(item, slot);
        if (!item.occupied) {
            return true;
        }
        useLeft = !useLeft;
    }
    return false;
}

void CuckooHash::rebuild(Entry remaining, size_t slots) {
    // Собираем ключи из обеих таблиц и тот, который остался после вытеснения.
    auto items = make_unique<Entry[]>(count);
    size_t saved = 0;
    for (size_t i = 0; i < capacity; ++i) {
        if (left[i].occupied) {
            items[saved] = move(left[i]);
            saved++;
        }
        if (right[i].occupied) {
            items[saved] = move(right[i]);
            saved++;
        }
    }
    items[saved] = move(remaining);

    // При неудаче пробуем другие хеши. После нескольких попыток увеличиваем размер.
    int attempt = 0;
    while (true) {
        attempt++;
        reset(slots);
        ++rebuildCount;

        size_t inserted = 0;
        while (inserted < count) {
            Entry item = items[inserted];
            if (!place(item)) {
                break;
            }
            ++inserted;
        }
        if (inserted == count) {
            return;
        }
        if (attempt % attemptsBeforeGrowth == 0) {
            slots *= 2;
        }
    }
}

bool CuckooHash::save(ostream& output, Format format) const {
    DataWriter writer(output, format, "CuckooHash");
    for (size_t i = 0; i < capacity; i++) {
        if (left[i].occupied) {
            writer.item(left[i].key);
            writer.write(left[i].value);
        }
        if (right[i].occupied) {
            writer.item(right[i].key);
            writer.write(right[i].value);
        }
    }
    return writer.endSequence();
}

bool CuckooHash::load(istream& input, Format format) {
    DataReader reader(input, format, "CuckooHash");
    CuckooHash loaded;
    string key;
    while (reader.nextItem(key)) {
        int value;
        if (!reader.read(value) || loaded.get(key) != nullptr) {
            return false;
        }
        loaded.set(key, value);
    }
    if (!reader.sequenceComplete()) {
        return false;
    }
    loaded.resetChecks();
    swap(*this, loaded);
    return true;
}
