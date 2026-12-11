#include "TestRunner.h"

#include "Array.h"
#include "CuckooHash.h"
#include "DoublyList.h"
#include "FullBinaryTree.h"
#include "HashTable.h"
#include "Queue.h"
#include "SinglyList.h"
#include "Stack.h"

#include <sstream>
#include <string>

using namespace std;

namespace {

template <class Table>
void expectValue(TestRunner& test, Table& table, const string& key, int expected) {
    const int* value = table.get(key);
    ASSERT(value != nullptr);
    EXPECT(*value == expected);
}

template <class Table>
void checkHashOperations(TestRunner& test) {
    Table table(0);
    EXPECT(table.size() == 0);
    EXPECT(table.get("нет") == nullptr);
    EXPECT(!table.remove("нет"));

    // Малый начальный размер вынуждает обе таблицы расширяться.
    for (int i = 0; i < 250; i++) {
        table.set(to_string(i), i * 2);
    }
    ASSERT(table.size() == 250);
    for (int i = 0; i < 250; i++) {
        expectValue(test, table, to_string(i), i * 2);
    }
    EXPECT(table.checks() > 0);
    table.resetChecks();
    EXPECT(table.checks() == 0);

    table.set("1", -21);
    EXPECT(table.size() == 250);
    expectValue(test, table, "1", -21);
    EXPECT(table.remove("1"));
    EXPECT(!table.remove("1"));
    EXPECT(table.get("1") == nullptr);
    EXPECT(table.size() == 249);
}

void arrayIndices(TestRunner& test) {
    Array array;
    EXPECT(array.getSize() == 0);
    EXPECT(array.get(0).empty());
    EXPECT(!array.set(0, "X"));
    EXPECT(!array.remove(-1));
    EXPECT(!array.insert(1, "X"));

    ASSERT(array.pushBack("A"));
    ASSERT(array.pushBack("C"));
    ASSERT(array.insert(1, "B"));
    ASSERT(array.insert(0, "начало"));
    ASSERT(array.set(0, "X"));
    EXPECT(array.get(2) == "B");
    ASSERT(array.remove(1));
    EXPECT(array.get(1) == "B");
    EXPECT(array.getSize() == 3);
    ostringstream print;
    array.print(print);
    EXPECT(print.str().find("X B C") != string::npos);

    while (array.getSize() < 200) {
        ASSERT(array.pushBack("элемент"));
    }
    EXPECT(!array.pushBack("переполнение"));
    EXPECT(!array.insert(0, "переполнение"));
    EXPECT(!array.remove(array.getSize()));
}

void singlyList(TestRunner& test) {
    SinglyList list;
    string value;
    EXPECT(!list.get(-1, value));
    EXPECT(!list.get(0, value));
    EXPECT(!list.popFront());
    EXPECT(!list.popBack());
    EXPECT(!list.removeValue("X"));
    EXPECT(!list.removeBefore("X"));
    EXPECT(!list.removeAfter("X"));
    EXPECT(!list.insertBefore("X", "Y"));
    EXPECT(!list.insertAfter("X", "Y"));
    list.pushFront("B");
    ASSERT(list.insertBefore("B", "A"));
    ASSERT(list.insertAfter("B", "D"));
    ASSERT(list.insertBefore("D", "C"));
    EXPECT(!list.insertBefore("Z", "C"));
    EXPECT(!list.insertAfter("Z", "C"));
    EXPECT(!list.removeBefore("A"));
    EXPECT(!list.removeAfter("D"));
    EXPECT(!list.removeBefore("X"));
    EXPECT(!list.removeValue("Z"));
    EXPECT(list.contains("B"));
    ASSERT(list.get(2, value));
    EXPECT(value == "C");
    ostringstream forward, reverse;
    list.print(forward);
    list.printReverse(reverse);
    EXPECT(forward.str().find("A B C D") != string::npos);
    EXPECT(reverse.str().find("D C B A") != string::npos);

    // Удаляем середину, затем голову, хвост и единственный оставшийся узел.
    ASSERT(list.removeBefore("D"));
    ASSERT(list.removeBefore("B"));
    ASSERT(list.removeAfter("B"));
    ASSERT(list.removeValue("B"));
    EXPECT(!list.contains("D"));

    list.pushBack("A");
    list.pushBack("B");
    list.pushBack("C");
    ASSERT(list.removeValue("B"));
    ASSERT(list.removeValue("C"));
    ASSERT(list.popBack());
    list.pushBack("D");
    list.pushBack("E");
    list.pushBack("F");
    ASSERT(list.popBack());
    ASSERT(list.get(1, value));
    EXPECT(value == "E");
}

void doublyList(TestRunner& test) {
    DoublyList list;
    string value;
    EXPECT(!list.popFront());
    EXPECT(!list.popBack());
    EXPECT(!list.removeBefore("X"));
    EXPECT(!list.removeAfter("X"));
    EXPECT(!list.removeValue("X"));
    EXPECT(!list.insertBefore("X", "Y"));
    EXPECT(!list.insertAfter("X", "Y"));
    EXPECT(!list.get(-1, value));
    EXPECT(!list.get(0, value));
    list.pushBack("B");
    list.pushFront("A");
    list.pushBack("E");
    ASSERT(list.insertAfter("B", "D"));
    ASSERT(list.insertBefore("D", "C"));
    ASSERT(list.insertBefore("A", "H"));
    ASSERT(list.insertAfter("E", "F"));
    ASSERT(list.get(3, value));
    EXPECT(value == "C");
    EXPECT(!list.removeBefore("H"));
    EXPECT(!list.removeAfter("F"));

    ostringstream forward, backward;
    list.printForward(forward);
    list.printBackward(backward);
    EXPECT(forward.str().find("H A B C D E F") != string::npos);
    EXPECT(backward.str().find("F E D C B A H") != string::npos);

    ASSERT(list.removeAfter("B"));
    ASSERT(list.removeBefore("E"));
    ASSERT(list.removeValue("B"));
    ASSERT(list.popBack());
    ASSERT(list.popFront());
    ASSERT(list.popBack());
    ASSERT(list.popFront());
    EXPECT(!list.contains("A"));

    list.pushFront("Z");
    ASSERT(list.popFront());
    list.pushBack("Q");
    ASSERT(list.get(0, value));
    EXPECT(value == "Q");
}

void queueAndStack(TestRunner& test) {
    Queue queue;
    Stack stack;
    string value;
    EXPECT(!queue.pop(value));
    EXPECT(!queue.peek(value));
    EXPECT(!stack.pop(value));
    EXPECT(!stack.peek(value));
    queue.push("A");
    queue.push("B");
    stack.push("A");
    stack.push("B");
    ostringstream fifo, lifo;
    queue.print(fifo);
    stack.print(lifo);
    EXPECT(fifo.str().find("A B") != string::npos);
    EXPECT(lifo.str().find("B A") != string::npos);
    ASSERT(queue.peek(value));
    EXPECT(value == "A");
    ASSERT(stack.peek(value));
    EXPECT(value == "B");
    ASSERT(queue.pop(value));
    EXPECT(value == "A");
    ASSERT(queue.pop(value));
    EXPECT(value == "B");
    ASSERT(stack.pop(value));
    EXPECT(value == "B");
    ASSERT(stack.pop(value));
    EXPECT(value == "A");
    queue.push("C");
    ASSERT(queue.pop(value));
    EXPECT(value == "C");
}

void treeOperations(TestRunner& test) {
    FullBinaryTree tree;
    EXPECT(tree.isFull());
    EXPECT(!tree.remove("X"));
    EXPECT(!tree.addChildren("X", "L", "R"));
    ostringstream empty;
    tree.print(empty);
    EXPECT(empty.str().find("пусто") != string::npos);

    tree.insert("A");
    EXPECT(tree.isFull());
    tree.insert("B");
    EXPECT(!tree.isFull());
    tree.insert("C");
    EXPECT(tree.isFull());
    EXPECT(!tree.addChildren("A", "L", "R"));
    EXPECT(!tree.addChildren("X", "L", "R"));
    ASSERT(tree.addChildren("B", "D", "E"));
    EXPECT(tree.isFull());
    EXPECT(tree.contains("C"));
    EXPECT(!tree.contains("Z"));
    ostringstream display;
    tree.print(display);
    EXPECT(display.str().find("    C") != string::npos);
    ASSERT(tree.remove("A"));
    EXPECT(!tree.contains("A"));
    EXPECT(tree.contains("D"));
    EXPECT(tree.contains("E"));
    ASSERT(tree.remove("E"));
    ASSERT(tree.remove("C"));
    ASSERT(tree.remove("B"));
    ASSERT(tree.remove("D"));
    EXPECT(tree.isFull());
}

void hashOperations(TestRunner& test) {
    checkHashOperations<ChainedHash<int>>(test);
    checkHashOperations<CuckooHash>(test);
}

void chainedCollision(TestRunner& test) {
    string keys[3];
    int found = 0;
    for (int i = 0; found < 3; i++) {
        string key = to_string(i);
        if (hashKey(key, 0) % 8 == 0) {
            keys[found++] = key;
        }
    }

    ChainedHash<int> table(8);
    for (int i = 0; i < 3; i++) {
        table.set(keys[i], i);
    }
    table.resetChecks();
    expectValue(test, table, keys[0], 0);
    EXPECT(table.checks() == 3);
    ASSERT(table.remove(keys[1]));
    EXPECT(table.get(keys[1]) == nullptr);
    expectValue(test, table, keys[0], 0);
    expectValue(test, table, keys[2], 2);
}

void cuckooCycle(TestRunner& test) {
    // Берём те же начальные значения хеша, что и таблица.
    mt19937_64 random(2026);
    auto first = random();
    auto second = random();
    constexpr size_t slots = 16;
    string keys[3];
    int found = 0;
    for (int i = 0; found < 3; i++) {
        string key = to_string(i);
        if (hashKey(key, first) % slots == 0 && hashKey(key, second) % slots == 0) {
            keys[found++] = key;
        }
    }

    CuckooHash table(slots);
    for (int i = 0; i < 3; i++) {
        table.set(keys[i], i);
    }
    ASSERT(table.size() == 3);
    EXPECT(table.rebuilds() > 0);
    for (int i = 0; i < 3; i++) {
        expectValue(test, table, keys[i], i);
    }
}

void addPairOfChildren(TestRunner& test) {
    FullBinaryTree tree;
    tree.insert("A");
    ASSERT(tree.addChildren("A", "B", "C"));
    EXPECT(tree.isFull());
    EXPECT(!tree.addChildren("A", "X", "Y"));
    EXPECT(tree.contains("B"));
    EXPECT(tree.contains("C"));
}

void updateHashKey(TestRunner& test) {
    ChainedHash<int> chains;
    CuckooHash cuckoo;
    for (int value = 1; value <= 3; value++) {
        chains.set("ключ", value);
        cuckoo.set("ключ", value);
    }
    ASSERT(chains.get("ключ") != nullptr);
    ASSERT(cuckoo.get("ключ") != nullptr);
    EXPECT(*chains.get("ключ") == 3);
    EXPECT(*cuckoo.get("ключ") == 3);
    EXPECT(chains.size() == 1u);
    EXPECT(cuckoo.size() == 1u);
}

}

void runStructureTests(TestRunner& test) {
    test.run("Array.InsertAndRemove", arrayIndices);
    test.run("SinglyList.NeighboursAndEnds", singlyList);
    test.run("DoublyList.ForwardAndBackward", doublyList);
    test.run("QueueAndStack.FifoAndLifo", queueAndStack);
    test.run("FullBinaryTree.InsertAndRemove", treeOperations);
    test.run("HashTables.InsertUpdateAndRemove", hashOperations);
    test.run("ChainedHash.Collisions", chainedCollision);
    test.run("CuckooHash.RebuildAfterCycle", cuckooCycle);
    test.run("FullBinaryTreeTest.PairOfChildrenKeepsTreeFull", addPairOfChildren);
    test.run("HashTableTest.UpdatingKeyPreservesSize", updateHashKey);
}
