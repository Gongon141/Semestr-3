#include "../structures/DoublyList.h"
#include "../structures/HashTable.h"
#include "Tasks.h"

#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace std;

class LFUCache {
private:
    struct Entry {
        string value;
        size_t frequency;
        DoublyList::Node* position;
    };

    size_t capacity;
    size_t minFrequency = 0;
    ChainedHash<Entry> entries;            // Ключ → значение и частота.
    ChainedHash<DoublyList> frequencyLists; // Частота → список ключей.

    void recordUse(const string& key, Entry& entry) {
        // Например, после GET ключ переходит из списка «2 обращения» в список «3 обращения».
        string oldFrequency = to_string(entry.frequency);
        size_t nextFrequency = entry.frequency + 1;
        DoublyList& nextList = frequencyLists.getOrCreate(to_string(nextFrequency));
        nextList.pushFront(key);

        DoublyList* oldList = frequencyLists.get(oldFrequency);
        oldList->removeNode(entry.position);
        if (oldList->head == nullptr) {
            frequencyLists.remove(oldFrequency);
            if (minFrequency == entry.frequency) {
                minFrequency = nextFrequency;
            }
        }

        entry.frequency = nextFrequency;
        entry.position = nextList.head;
    }

    void evict() {
        // При равной частоте удаляем ключ, к которому дольше всего не обращались.
        string frequency = to_string(minFrequency);
        DoublyList* list = frequencyLists.get(frequency);
        DoublyList::Node* oldest = list->tail;
        entries.remove(oldest->value);
        list->removeNode(oldest);
        if (list->head == nullptr) {
            frequencyLists.remove(frequency);
        }
    }

public:
    explicit LFUCache(size_t size) {
        capacity = size;
    }

    bool get(const string& key, string& result) {
        Entry* entry = entries.get(key);
        if (entry == nullptr) {
            return false;
        }
        result = entry->value;
        recordUse(key, *entry);
        return true;
    }

    void set(const string& key, const string& value) {
        if (capacity == 0) {
            return;
        }
        Entry* entry = entries.get(key);
        if (entry != nullptr) {
            entry->value = value;
            recordUse(key, *entry);
            return;
        }
        if (entries.size() == capacity) {
            evict();
        }
        // Новый ключ начинает с одного обращения и становится первым в своей группе.
        DoublyList& list = frequencyLists.getOrCreate("1");
        list.pushFront(key);
        entries.set(key, Entry{value, 1, list.head});
        minFrequency = 1;
    }
};

void runCache(istream& input, ostream& output, ostream* liveOutput) {
    int capacity;
    int count;
    if (!(input >> capacity >> count) || capacity < 0 || count < 0) {
        throw runtime_error("укажи ёмкость кэша и количество команд");
    }
    LFUCache cache(static_cast<size_t>(capacity));
    // Собираем итоговую строку со всеми ответами в порядке команд GET.
    ostringstream answers;
    bool firstAnswer = true;
    for (int i = 0; i < count; ++i) {
        string command;
        string key;
        string value;
        if (!(input >> command >> key)) {
            throw runtime_error("неполная команда кэша");
        }
        if (command == "SET") {
            if (!(input >> value)) {
                throw runtime_error("укажи значение для SET");
            }
            cache.set(key, value);
        } else if (command == "GET") {
            if (!cache.get(key, value)) {
                value = "-1";
            }
            if (liveOutput != nullptr) {
                *liveOutput << "GET " << key << " -> " << value << '\n';
            }
            if (!firstAnswer) {
                answers << ' ';
            }
            answers << value;
            firstAnswer = false;
        } else {
            throw runtime_error("неизвестная команда " + command);
        }
    }
    output << answers.str() << '\n';
}
