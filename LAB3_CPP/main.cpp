#include "Array.h"
#include "Console.h"
#include "CuckooHash.h"
#include "DoublyList.h"
#include "FullBinaryTree.h"
#include "HashTable.h"
#include "Queue.h"
#include "SinglyList.h"
#include "Stack.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace std;

namespace {

// Без каталога используем поток в памяти. С каталогом создаём два файла на класс.
template <class Structure>
void demonstrate(const Structure& source, const string& name, const filesystem::path& directory) {
    for (Format format : {Format::Binary, Format::Text}) {
        string extension = format == Format::Binary ? ".bin" : ".txt";
        Structure restored;
        bool success;
        if (directory.empty()) {
            stringstream buffer;
            success = source.save(buffer, format) && restored.load(buffer, format);
        } else {
            auto path = directory / (name + extension);
            ofstream output(path, ios::binary);
            bool saved = source.save(output, format);
            output.close();
            ifstream input(path, ios::binary);
            success = saved && output && restored.load(input, format);
        }
        if (!success) {
            throw runtime_error("не удалось сохранить или прочитать " + name + extension);
        }
        cout << name << extension << " — данные восстановлены\n";
    }
}

void runDemo(const filesystem::path& directory) {
    Array array;
    array.pushBack("первый элемент");
    array.pushBack("второй элемент");
    demonstrate(array, "array", directory);

    SinglyList singly;
    singly.pushFront("B");
    singly.pushFront("A");
    demonstrate(singly, "singly_list", directory);

    DoublyList doubly;
    doubly.pushBack("A");
    doubly.pushBack("B");
    demonstrate(doubly, "doubly_list", directory);

    Queue queue;
    queue.push("первый");
    queue.push("второй");
    demonstrate(queue, "queue", directory);

    Stack stack;
    stack.push("низ");
    stack.push("верх");
    demonstrate(stack, "stack", directory);

    FullBinaryTree tree;
    tree.insert("корень");
    tree.addChildren("корень", "левый", "правый");
    demonstrate(tree, "full_binary_tree", directory);

    ChainedHash<int> chains;
    chains.set("один", 1);
    chains.set("два", 2);
    demonstrate(chains, "chained_hash", directory);

    CuckooHash cuckoo;
    cuckoo.set("один", 1);
    cuckoo.set("два", 2);
    demonstrate(cuckoo, "cuckoo_hash", directory);
}

void printUsage(ostream& output) {
    output << "Меню: ./lab3\n"
           << "Команды: ./lab3 --interactive структура\n"
           << "Структуры: array, slist, dlist, queue, stack, tree, chains, cuckoo\n"
           << "Демонстрация сохранения: ./lab3 --demo или ./lab3 каталог\n";
}

void runMenu() {
    const char* names[] = {"array", "slist", "dlist", "queue", "stack", "tree", "chains", "cuckoo"};
    cout << "Выбери структуру\n"
         << "1. Массив\n"
         << "2. Односвязный список\n"
         << "3. Двусвязный список\n"
         << "4. Очередь\n"
         << "5. Стек\n"
         << "6. Дерево\n"
         << "7. Хеш-таблица с цепочками\n"
         << "8. Хеш-таблица с кукушкой\n"
         << "0. Выход\n";

    string choice;
    while (true) {
        cout << "Номер: ";
        if (!getline(cin, choice) || choice == "0") {
            return;
        }
        if (choice.size() == 1 && choice[0] >= '1' && choice[0] <= '8') {
            cout << "Введи help для списка команд или exit для выхода.\n";
            runConsole(names[choice[0] - '1'], cin, cout);
            return;
        }
        cout << "Введи число от 0 до 8.\n";
    }
}

}

// Сигнатура main соответствует стандартной точке входа C++.
// cppcheck-suppress constParameter
int main(int argc, char* argv[]) {
    if (argc == 2 && string(argv[1]) == "--help") {
        printUsage(cout);
        return 0;
    }

    try {
        if (argc == 1) {
            runMenu();
            return 0;
        }
        if (argc >= 2 && string(argv[1]) == "--interactive") {
            if (argc == 3 && runConsole(argv[2], cin, cout)) {
                return 0;
            }
            printUsage(cerr);
            return 1;
        }
        if (argc > 2) {
            printUsage(cerr);
            return 1;
        }

        filesystem::path directory;
        if (string(argv[1]) != "--demo") {
            directory = argv[1];
            filesystem::create_directories(directory);
        }
        runDemo(directory);
    } catch (const exception& error) {
        cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
}
