#include "Console.h"

#include "Array.h"
#include "CuckooHash.h"
#include "DoublyList.h"
#include "FullBinaryTree.h"
#include "HashTable.h"
#include "Queue.h"
#include "SinglyList.h"
#include "Stack.h"

#include <fstream>
#include <iomanip>
#include <sstream>

using namespace std;

namespace {

bool endOfLine(istringstream& input) {
    input >> ws;
    return input.eof();
}

bool readInt(istringstream& input, int& value) {
    string word;
    if (!(input >> word)) {
        return false;
    }

    // Читаем число целиком, чтобы "1abc" не стало индексом 1.
    istringstream number(word);
    return (number >> value) && number.eof();
}

bool succeeded(bool condition, ostream& output) {
    if (condition) {
        output << "OK\n";
    }
    return condition;
}

void showFound(bool found, ostream& output) {
    output << (found ? "YES" : "NO") << '\n';
}

// Любая структура использует свой save/load с одним и тем же форматом команды.
template <class Structure>
bool fileCommand(Structure& structure, const string& command, istringstream& args) {
    string formatName;
    string path;
    if (!(args >> formatName >> quoted(path)) || path.empty() || !endOfLine(args)) {
        return false;
    }

    Format format;
    if (formatName == "text") {
        format = Format::Text;
    } else if (formatName == "binary") {
        format = Format::Binary;
    } else {
        return false;
    }

    if (command == "save") {
        ofstream file(path, ios::binary);
        bool saved = file && structure.save(file, format);
        file.close();
        return saved && static_cast<bool>(file);
    }

    ifstream file(path, ios::binary);
    return file && structure.load(file, format);
}

bool arrayCommand(Array& array, const string& command, istringstream& args, ostream& out) {
    if (command == "print" && endOfLine(args)) {
        array.print(out);
        return true;
    }
    if (command == "size" && endOfLine(args)) {
        out << array.getSize() << '\n';
        return true;
    }

    string value;
    if (command == "push") {
        return (args >> quoted(value)) && endOfLine(args) && succeeded(array.pushBack(value), out);
    }

    int index;
    if (!readInt(args, index)) {
        return false;
    }
    if (command == "get" && endOfLine(args) && index >= 0 && index < array.getSize()) {
        out << array.get(index) << '\n';
        return true;
    }
    if (command == "remove" && endOfLine(args)) {
        return succeeded(array.remove(index), out);
    }
    if ((command == "insert" || command == "set") && (args >> quoted(value)) && endOfLine(args)) {
        bool changed;
        if (command == "insert") {
            changed = array.insert(index, value);
        } else {
            changed = array.set(index, value);
        }
        return succeeded(changed, out);
    }
    return false;
}

void showList(const SinglyList& list, bool reverse, ostream& out) {
    if (reverse) {
        list.printReverse(out);
    } else {
        list.print(out);
    }
}

void showList(const DoublyList& list, bool reverse, ostream& out) {
    if (reverse) {
        list.printBackward(out);
    } else {
        list.printForward(out);
    }
}

template <class List>
bool listCommand(List& list, const string& command, istringstream& args, ostream& out) {
    if ((command == "print" || command == "reverse") && endOfLine(args)) {
        showList(list, command == "reverse", out);
        return true;
    }
    if (command == "popfront" && endOfLine(args)) {
        return succeeded(list.popFront(), out);
    }
    if (command == "popback" && endOfLine(args)) {
        return succeeded(list.popBack(), out);
    }

    string value;
    if (command == "get") {
        int index;
        if (readInt(args, index) && endOfLine(args) && list.get(index, value)) {
            out << value << '\n';
            return true;
        }
        return false;
    }
    if (!(args >> quoted(value))) {
        return false;
    }
    if (command == "before" || command == "after") {
        string added;
        if (!(args >> quoted(added)) || !endOfLine(args)) {
            return false;
        }
        if (command == "before") {
            return succeeded(list.insertBefore(value, added), out);
        }
        return succeeded(list.insertAfter(value, added), out);
    }
    if (!endOfLine(args)) {
        return false;
    }
    if (command == "pushfront") {
        list.pushFront(value);
    } else if (command == "pushback") {
        list.pushBack(value);
    } else if (command == "contains") {
        showFound(list.contains(value), out);
        return true;
    } else if (command == "remove") {
        return succeeded(list.removeValue(value), out);
    } else if (command == "removebefore") {
        return succeeded(list.removeBefore(value), out);
    } else if (command == "removeafter") {
        return succeeded(list.removeAfter(value), out);
    } else {
        return false;
    }

    return succeeded(true, out);
}

template <class Structure>
bool linearCommand(Structure& structure, const string& command, istringstream& args, ostream& out) {
    string value;
    if (command == "push" && (args >> quoted(value)) && endOfLine(args)) {
        structure.push(value);
        return succeeded(true, out);
    }
    if (!endOfLine(args)) {
        return false;
    }
    if (command == "print") {
        structure.print(out);
        return true;
    }
    if ((command == "pop" && structure.pop(value)) ||
        (command == "peek" && structure.peek(value))) {
        out << value << '\n';
        return true;
    }
    return false;
}

bool treeCommand(FullBinaryTree& tree, const string& command, istringstream& args, ostream& out) {
    if (command == "print" && endOfLine(args)) {
        tree.print(out);
        return true;
    }
    if (command == "full" && endOfLine(args)) {
        showFound(tree.isFull(), out);
        return true;
    }

    string value;
    if (!(args >> quoted(value))) {
        return false;
    }
    if (command == "children") {
        string left;
        string right;
        return (args >> quoted(left) >> quoted(right)) && endOfLine(args)
               && succeeded(tree.addChildren(value, left, right), out);
    }
    if (!endOfLine(args)) {
        return false;
    }
    if (command == "insert") {
        tree.insert(value);
        return succeeded(true, out);
    }
    if (command == "remove") {
        return succeeded(tree.remove(value), out);
    }
    if (command == "contains") {
        showFound(tree.contains(value), out);
        return true;
    }
    return false;
}

template <class Table>
bool hashCommand(Table& table, const string& command, istringstream& args, ostream& out) {
    if (command == "size" && endOfLine(args)) {
        out << table.size() << '\n';
        return true;
    }

    string key;
    if (!(args >> quoted(key))) {
        return false;
    }
    if (command == "set") {
        int value;
        if (!readInt(args, value) || !endOfLine(args)) {
            return false;
        }
        table.set(key, value);
        return succeeded(true, out);
    }
    if (!endOfLine(args)) {
        return false;
    }
    if (command == "get") {
        const int* value = table.get(key);
        if (value == nullptr) {
            out << "NOT FOUND\n";
        } else {
            out << *value << '\n';
        }
        return true;
    }
    if (command == "remove") {
        return succeeded(table.remove(key), out);
    }
    return false;
}

const char* listHelp =
    "pushfront value | pushback value | before key value | after key value\n"
    "popfront | popback | remove value | removebefore key | removeafter key\n"
    "get index | contains value | print | reverse\n";
const char* linearHelp = "push value | pop | peek | print\n";
const char* hashHelp = "set key number | get key | remove key | size\n";

// Каждая строка ввода разбирается отдельно. Ошибка не прерывает работу.
template <class Structure, class Handler>
void readCommands(Structure& structure, Handler handle, const char* help,
                  istream& in, ostream& out) {
    string line;
    while (getline(in, line)) {
        istringstream args(line);
        string command;
        if (!(args >> command)) {
            continue;
        }
        if (command == "exit" && endOfLine(args)) {
            return;
        }
        if (command == "help" && endOfLine(args)) {
            out << help << "save text|binary file | load text|binary file | exit\n";
            continue;
        }

        bool ok;
        if (command == "save" || command == "load") {
            ok = succeeded(fileCommand(structure, command, args), out);
        } else {
            ok = handle(structure, command, args, out);
        }
        if (!ok) {
            out << "ERROR\n";
        }
    }
}

}

bool runConsole(const string& name, istream& input, ostream& output) {
    if (name == "array") {
        Array array;
        readCommands(array, arrayCommand, "push value | insert index value | set index value\n"
                     "get index | remove index | print | size\n", input, output);
    } else if (name == "slist") {
        SinglyList list;
        readCommands(list, listCommand<SinglyList>, listHelp, input, output);
    } else if (name == "dlist") {
        DoublyList list;
        readCommands(list, listCommand<DoublyList>, listHelp, input, output);
    } else if (name == "queue") {
        Queue queue;
        readCommands(queue, linearCommand<Queue>, linearHelp, input, output);
    } else if (name == "stack") {
        Stack stack;
        readCommands(stack, linearCommand<Stack>, linearHelp, input, output);
    } else if (name == "tree") {
        FullBinaryTree tree;
        readCommands(tree, treeCommand, "insert value | children parent left right\n"
                     "remove value | contains value | full | print\n", input, output);
    } else if (name == "chains") {
        ChainedHash<int> table;
        readCommands(table, hashCommand<ChainedHash<int>>, hashHelp, input, output);
    } else if (name == "cuckoo") {
        CuckooHash table;
        readCommands(table, hashCommand<CuckooHash>, hashHelp, input, output);
    } else {
        return false;
    }
    return true;
}
