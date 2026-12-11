#include "Array.h"
#include "CuckooHash.h"
#include "DoublyList.h"
#include "FullBinaryTree.h"
#include "HashTable.h"
#include "Queue.h"
#include "SinglyList.h"
#include "Stack.h"

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <string>

using namespace std;

namespace {

// Запись результата заставляет компилятор выполнять вызов в цикле.
volatile size_t resultSink = 0;

template <class Operation>
void measure(const string& name, int elements, int iterations, Operation operation) {
    double times[3];
    for (double& time : times) {
        auto start = chrono::steady_clock::now();
        for (int i = 0; i < iterations; i++) {
            resultSink = operation();
        }
        auto elapsed = chrono::steady_clock::now() - start;
        time = chrono::duration<double, nano>(elapsed).count() / iterations;
    }

    sort(begin(times), end(times));
    cout << name << '\t' << elements << '\t' << iterations << '\t'
         << fixed << setprecision(2) << times[1] << '\n';
}

void arrayRead(int size) {
    Array array;
    for (int i = 0; i < size; i++) {
        array.pushBack("value");
    }
    const int index = size - 1;
    measure("Array.Get", size, 100000, [&]() {
        return array.get(index).size();
    });
}

template <class List>
void listFind(const string& name, int size) {
    List list;
    for (int i = 1; i < size; i++) {
        list.pushBack("value");
    }
    list.pushBack("last");
    const string key = "last";
    // Поиск последнего элемента проходит через весь список.
    measure(name, size, 10000, [&]() {
        return list.contains(key);
    });
}

template <class Container>
void pushPop(const string& name) {
    Container container;
    const string value = "value";
    string removed;
    measure(name, 1, 100000, [&]() {
        container.push(value);
        return container.pop(removed);
    });
}

void treeFind(int size) {
    FullBinaryTree tree;
    for (int i = 1; i <= size; i++) {
        tree.insert(to_string(i));
    }
    const string key = to_string(size);
    measure("FullBinaryTree.Find", size, 10000, [&]() {
        return tree.contains(key);
    });
}

template <class Table>
void hashFind(const string& name, int size) {
    Table table;
    for (int i = 0; i < size; i++) {
        table.set(to_string(i), i);
    }
    const string key = to_string(size / 2);
    measure(name, size, 100000, [&]() {
        const int* value = table.get(key);
        return value != nullptr ? *value : 0;
    });
}

}

int main() {
    cout << "Операция\tЭлементы\tПовторы\tМедиана, нс/операцию\n";
    for (int size : {100, 200}) {
        arrayRead(size);
    }
    for (int size : {100, 1000, 10000}) {
        listFind<SinglyList>("SinglyList.Find", size);
        listFind<DoublyList>("DoublyList.Find", size);
        hashFind<ChainedHash<int>>("ChainedHash.Find", size);
        hashFind<CuckooHash>("CuckooHash.Find", size);
    }
    pushPop<Queue>("Queue.PushPop");
    pushPop<Stack>("Stack.PushPop");
    for (int size : {31, 255, 1023}) {
        treeFind(size);
    }
}
