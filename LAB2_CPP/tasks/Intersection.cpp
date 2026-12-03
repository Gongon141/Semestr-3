#include "Tasks.h"
#include "../structures/Set.h"
#include "../structures/SinglyList.h"

#include <cstdint>
#include <iostream>
#include <stdexcept>

using namespace std;

namespace {

struct Group {
    Set members;                   // Множество из задания 2.
    SinglyList<string> printOrder; // Порядок первого появления для вывода.
};

char readDelimiter(istream& input) {
    char symbol;
    if (!(input >> symbol)) {
        throw runtime_error("ввод множеств не завершён");
    }
    return symbol;
}

uint64_t readNatural(istream& input) {
    input >> ws;
    int first = input.peek();
    if (first < '0' || first > '9') {
        throw runtime_error("ожидалось натуральное число");
    }

    uint64_t value;
    if (!(input >> value)) {
        throw runtime_error("слишком большое число в множестве");
    }
    return value;
}

void readGroup(istream& input, Group& group) {
    if (readDelimiter(input) != '{') {
        throw runtime_error("ожидалась открывающая скобка {");
    }
    input >> ws;
    if (input.peek() == '}') {
        input.get();
        return;
    }

    while (true) {
        string value = to_string(readNatural(input));
        // В список для вывода попадают только впервые добавленные числа.
        if (group.members.add(value)) {
            group.printOrder.pushBack(value);
        }

        char separator = readDelimiter(input);
        if (separator == '}') {
            return;
        }
        if (separator != ',') {
            throw runtime_error("элементы должны разделяться запятыми");
        }
    }
}

void readGroups(istream& input, SinglyList<Group>& groups) {
    if (readDelimiter(input) != '{') {
        throw runtime_error("формат: {{1,2},{2,3}}");
    }

    while (true) {
        Group& group = groups.pushBack();
        readGroup(input, group);
        char separator = readDelimiter(input);
        if (separator == '}') {
            break;
        }
        if (separator != ',') {
            throw runtime_error("множества должны разделяться запятыми");
        }
    }
    if (groups.firstNode()->next == nullptr) {
        throw runtime_error("нужно хотя бы два множества");
    }
}

void printGroup(ostream& output, const Group& group) {
    output << '{';
    for (auto* node = group.printOrder.firstNode(); node != nullptr; node = node->next) {
        output << node->value;
        if (node->next != nullptr) {
            output << ", ";
        }
    }
    output << '}';
}

} // namespace

void runIntersection(istream& input, ostream& output) {
    SinglyList<Group> groups;
    readGroups(input, groups);

    auto* first = groups.firstNode();
    Group* bestLeft = &first->value;
    Group* bestRight = &first->next->value;
    size_t bestCount = 0;

    // Правое множество всегда идёт после левого, поэтому каждая пара встречается один раз.
    for (auto* leftNode = first; leftNode != nullptr; leftNode = leftNode->next) {
        Group& left = leftNode->value;
        for (auto* rightNode = leftNode->next; rightNode != nullptr; rightNode = rightNode->next) {
            Group& right = rightNode->value;
            // Перебираем элементы меньшего множества, в большем только ищем.
            size_t count;
            if (left.members.size() <= right.members.size()) {
                count = left.members.countCommon(right.members);
            } else {
                count = right.members.countCommon(left.members);
            }

            // Если общих элементов поровну, выбираем последнюю подходящую пару.
            if (count >= bestCount) {
                bestLeft = &left;
                bestRight = &right;
                bestCount = count;
            }
        }
    }

    output << '{';
    printGroup(output, *bestLeft);
    output << ", ";
    printGroup(output, *bestRight);
    output << "}, количество общих элементов: " << bestCount << "\nОбщие элементы:";
    for (auto* node = bestLeft->printOrder.firstNode(); node != nullptr; node = node->next) {
        if (bestRight->members.contains(node->value)) {
            output << ' ' << node->value;
        }
    }
    output << '\n';
}
