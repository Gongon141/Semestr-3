#include "Tasks.h"
#include "../structures/FullBinaryTree.h"

#include <cstdint>
#include <iostream>
#include <stdexcept>

using namespace std;

void runTree(istream& input, ostream& output) {
    // Узлы берём из FullBinaryTree. В этом задании место узла определяет его число.
    FullBinaryTree tree;
    int64_t value;
    // Ноль завершает ввод. Все предыдущие числа вставляем по правилам дерева поиска.
    while (true) {
        if (!(input >> value)) {
            throw runtime_error("ожидалось число или завершающий ноль");
        }
        if (value == 0) {
            break;
        }
        tree.insertSearchValue(value);
    }

    // Развилка — это узел, у которого есть и левый, и правый ребёнок.
    tree.printForks(output);
}
