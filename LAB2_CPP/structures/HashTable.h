#pragma once

#include "HashKey.h"
#include "SinglyList.h"

#include <cstddef>
#include <memory>
#include <string>

using namespace std;

// Ключ всегда строка. Тип Value зависит от того, что хотим найти по ключу.
template <class Value>
class ChainedHash {
private:
    struct Entry {
        string key;
        Value value;
    };

    // Один список хранит все пары, хеш которых указал на эту ячейку.
    using Bucket = SinglyList<Entry>;
    using Node = typename Bucket::Node;

    unique_ptr<Bucket[]> buckets;
    size_t capacity;
    size_t count = 0;
    size_t comparisons = 0;

    size_t index(const string& key) const {
        return hashKey(key, 0) % capacity;
    }

    void grow() {
        size_t newCapacity = capacity * 2;
        auto larger = make_unique<Bucket[]>(newCapacity);

        // Размер изменился, поэтому заново вычисляем номер ячейки каждого ключа.
        // Переносим сами узлы. Указатели на значения остаются действительными.
        for (size_t i = 0; i < capacity; i++) {
            while (buckets[i].firstNode() != nullptr) {
                Node* node = buckets[i].detachAfter(nullptr);
                size_t slot = hashKey(node->value.key, 0) % newCapacity;
                larger[slot].attachFront(node);
            }
        }

        buckets.swap(larger);
        capacity = newCapacity;
    }

public:
    explicit ChainedHash(size_t slots = 8) {
        if (slots == 0) {
            slots = 1;
        }
        capacity = slots;
        buckets = make_unique<Bucket[]>(capacity);
    }

    Value* get(const string& key) {
        // Достаточно проверить одну цепочку, в которую попал хеш ключа.
        Node* node = buckets[index(key)].firstNode();
        while (node != nullptr) {
            comparisons++;
            Entry& entry = node->value;
            if (entry.key == key) {
                return &entry.value;
            }
            node = node->next;
        }
        return nullptr;
    }

    // Возвращаем значение по ключу. Для нового ключа создаём запись.
    Value& getOrCreate(const string& key) {
        Value* existing = get(key);
        if (existing != nullptr) {
            return *existing;
        }

        if (count >= capacity * 3 / 4) {
            grow();
        }

        Node* node = new Node{{key, {}}, nullptr};
        buckets[index(key)].attachFront(node);
        count++;
        return node->value.value;
    }

    void set(const string& key, const Value& value) {
        getOrCreate(key) = value;
    }

    bool remove(const string& key) {
        Bucket& bucket = buckets[index(key)];
        Node* previous = nullptr;
        Node* node = bucket.firstNode();
        while (node != nullptr) {
            comparisons++;
            if (node->value.key == key) {
                bucket.detachAfter(previous);
                delete node;
                count--;
                return true;
            }
            previous = node;
            node = node->next;
        }
        return false;
    }

    size_t size() const {
        return count;
    }

    size_t checks() const {
        return comparisons;
    }

    void resetChecks() {
        comparisons = 0;
    }
};
