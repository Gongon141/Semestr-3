#include "Tasks.h"
#include "../structures/HashTable.h"
#include "../structures/Set.h"

#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace std;

namespace {

void execute(const string& command, Set* set, const string& value, ostream& output) {
    if (command == "SETADD") {
        // Повторная команда успешна, но второго экземпляра в множестве не будет.
        set->add(value);
        output << "OK\n";
    } else if (command == "SETDEL") {
        if (set != nullptr && set->remove(value)) {
            output << "OK\n";
        } else {
            output << "FALSE\n";
        }
    } else if (command == "SET_AT") {
        if (set != nullptr && set->contains(value)) {
            output << "TRUE\n";
        } else {
            output << "FALSE\n";
        }
    } else {
        throw runtime_error("неизвестная команда множества " + command);
    }
}

} // namespace

void runSet(istream& input, ostream& output) {
    Set defaultSet;
    ChainedHash<Set> namedSets;

    string line;
    while (getline(input, line)) {
        istringstream query(line);
        string command;
        string first;
        if (!(query >> command)) {
            continue;
        }
        if (!(query >> first)) {
            throw runtime_error("укажи значение после команды " + command);
        }

        // SETADD 3 работает с общим множеством, SETADD A 3 — с множеством A.
        string value;
        if (!(query >> value)) {
            execute(command, &defaultSet, first, output);
            continue;
        }

        string extra;
        if (query >> extra) {
            throw runtime_error("лишние аргументы в запросе");
        }

        const string& name = first;
        Set* selected;
        if (command == "SETADD") {
            selected = &namedSets.getOrCreate(name);
        } else {
            selected = namedSets.get(name);
        }
        execute(command, selected, value, output);
    }
}
