#include "TestRunner.h"

#include "Array.h"
#include "CuckooHash.h"
#include "DoublyList.h"
#include "FullBinaryTree.h"
#include "HashTable.h"
#include "Queue.h"
#include "SinglyList.h"
#include "Stack.h"

#include <limits>
#include <sstream>
#include <string>

using namespace std;

namespace {

template <class Structure>
string packed(TestRunner& test, const Structure& structure, Format format) {
    ostringstream out;
    ASSERT(structure.save(out, format));
    return out.str();
}

template <class Structure>
bool restore(Structure& structure, const string& data, Format format) {
    istringstream input(data);
    return structure.load(input, format);
}

template <class Structure>
void roundTrip(TestRunner& test, const Structure& original, Structure& target, Format format) {
    ASSERT(restore(target, packed(test, original, format), format));
}

template <class Table>
void checkHashFiles(TestRunner& test, Format format, const string& type) {
    Table original;
    original.set("ключ с пробелами", numeric_limits<int>::min());
    original.set("", 0);
    original.set("А\nБ", numeric_limits<int>::max());

    Table loaded;
    loaded.set("старое", 55);
    roundTrip(test, original, loaded, format);
    EXPECT(loaded.get("старое") == nullptr);
    EXPECT(loaded.size() == 3);
    const int* words = loaded.get("ключ с пробелами");
    const int* zero = loaded.get("");
    const int* newline = loaded.get("А\nБ");
    ASSERT(words != nullptr);
    ASSERT(zero != nullptr);
    ASSERT(newline != nullptr);
    EXPECT(*words == numeric_limits<int>::min());
    EXPECT(*zero == 0);
    EXPECT(*newline == numeric_limits<int>::max());

    string incomplete = packed(test, original, format);
    incomplete.resize(incomplete.size() / 2);
    EXPECT(!restore(loaded, incomplete, format));
    EXPECT(loaded.size() == 3);

    ostringstream duplicated;
    DataWriter writer(duplicated, format, type);
    writer.item("дубль");
    writer.write(10);
    writer.item("дубль");
    writer.write(11);
    ASSERT(writer.endSequence());
    EXPECT(!restore(loaded, duplicated.str(), format));
    EXPECT(loaded.size() == 3);

    Table empty;
    roundTrip(test, empty, loaded, format);
    EXPECT(loaded.size() == 0);
}

void linearFiles(TestRunner& test, Format format) {
    const string first = "А Б\n\"#\\";
    const string longValue(5000, 'x');
    const string embeddedZero("a\0b", 3);
    Array array, otherArray;
    ASSERT(array.pushBack(first));
    ASSERT(array.pushBack(embeddedZero));
    ASSERT(array.pushBack(longValue));
    ASSERT(otherArray.pushBack("старое"));
    roundTrip(test, array, otherArray, format);
    ASSERT(otherArray.getSize() == 3);
    EXPECT(otherArray.get(0) == first);
    EXPECT(otherArray.get(1) == embeddedZero);
    EXPECT(otherArray.get(2) == longValue);

    SinglyList singly, otherSingly;
    singly.pushBack(first);
    singly.pushBack("");
    singly.pushBack("последний");
    otherSingly.pushBack("старое");
    roundTrip(test, singly, otherSingly, format);
    string value;
    ASSERT(otherSingly.get(1, value));
    EXPECT(value.empty());
    ASSERT(otherSingly.get(2, value));
    EXPECT(value == "последний");
    EXPECT(!otherSingly.contains("старое"));

    DoublyList doubly, otherDoubly;
    doubly.pushBack(first);
    doubly.pushBack("");
    otherDoubly.pushBack("старое");
    roundTrip(test, doubly, otherDoubly, format);
    ASSERT(otherDoubly.popBack());
    ASSERT(otherDoubly.get(0, value));
    EXPECT(value == first);

    Queue queue, otherQueue;
    queue.push(first);
    queue.push("второй");
    otherQueue.push("старое");
    roundTrip(test, queue, otherQueue, format);
    ASSERT(otherQueue.pop(value));
    EXPECT(value == first);
    ASSERT(otherQueue.pop(value));
    EXPECT(value == "второй");
    EXPECT(!otherQueue.pop(value));

    Stack stack, otherStack;
    stack.push(first);
    stack.push("верх");
    otherStack.push("старое");
    roundTrip(test, stack, otherStack, format);
    ASSERT(otherStack.pop(value));
    EXPECT(value == "верх");
    ASSERT(otherStack.pop(value));
    EXPECT(value == first);
    EXPECT(!otherStack.pop(value));

    // Каждый load сохраняет прежний объект при чтении усечённого файла.
    string bad = packed(test, array, format);
    bad.resize(bad.size() / 2);
    EXPECT(!restore(otherArray, bad, format));
    EXPECT(otherArray.get(0) == first);
    EXPECT(!restore(otherSingly, "не заголовок", format));
    EXPECT(otherSingly.contains(first));
    EXPECT(!restore(otherDoubly, packed(test, stack, format), format));
    EXPECT(otherDoubly.contains(first));
    EXPECT(!restore(otherQueue, packed(test, stack, format), format));
    EXPECT(!restore(otherStack, packed(test, queue, format), format));
}

void treeFiles(TestRunner& test, Format format) {
    FullBinaryTree tree, restored;
    tree.insert("корень");
    ASSERT(tree.addChildren("корень", "#", "два слова"));
    ASSERT(tree.addChildren("#", "", "строка\nв две строки"));
    restored.insert("старое");
    roundTrip(test, tree, restored, format);
    EXPECT(restored.isFull());
    EXPECT(restored.contains("#"));
    EXPECT(restored.contains(""));
    EXPECT(!restored.contains("старое"));
    EXPECT(packed(test, tree, format) == packed(test, restored, format));
    string truncated = packed(test, tree, format);
    truncated.resize(truncated.size() - 3);
    EXPECT(!restore(restored, truncated, format));
    EXPECT(restored.contains("два слова"));

    FullBinaryTree empty;
    roundTrip(test, empty, restored, format);
    EXPECT(restored.isFull());
    EXPECT(!restored.contains("корень"));
}

void hashFiles(TestRunner& test, Format format) {
    checkHashFiles<ChainedHash<int>>(test, format, "ChainedHash");
    checkHashFiles<CuckooHash>(test, format, "CuckooHash");
    ChainedHash<string> strings, restored;
    strings.set("ключ", "два слова");
    roundTrip(test, strings, restored, format);
    ASSERT(restored.get("ключ") != nullptr);
    EXPECT(*restored.get("ключ") == "два слова");
}

void invalidFile(TestRunner& test) {
    Array original, loaded;
    ASSERT(original.pushBack("A"));
    ASSERT(loaded.pushBack("целое значение"));

    EXPECT(!restore(loaded, packed(test, original, Format::Text), Format::Binary));
    EXPECT(!restore(loaded, "LR3-T1\nArray\n0\n", Format::Text));
    EXPECT(!restore(loaded, "LR3-T1\n\"Array\"\n4294967296\n", Format::Text));
    EXPECT(!restore(loaded, "LR3-T1\n\"Array\"\n2\n", Format::Text));
    EXPECT(!restore(loaded, packed(test, original, Format::Binary) + "хвост", Format::Binary));
    EXPECT(!restore(loaded, packed(test, original, Format::Text) + "хвост", Format::Text));
    EXPECT(loaded.get(0) == "целое значение");

    ostringstream oversized;
    DataWriter writer(oversized, Format::Text, "Array");
    for (int i = 0; i < 201; i++) {
        writer.item("A");
    }
    ASSERT(writer.endSequence());
    EXPECT(!restore(loaded, oversized.str(), Format::Text));

    ostringstream failed;
    failed.setstate(ios::badbit);
    EXPECT(!original.save(failed, Format::Binary));
}

void binaryArray(TestRunner& test) {
    Array source;
    source.pushBack("");
    source.pushBack("два слова");

    stringstream file;
    ASSERT(source.save(file, Format::Binary));

    Array restored;
    ASSERT(restored.load(file, Format::Binary));
    EXPECT(restored.getSize() == 2);
    EXPECT(restored.get(0) == "");
    EXPECT(restored.get(1) == "два слова");
}

void wrongStructure(TestRunner& test) {
    Array array;
    array.pushBack("данные массива");
    stringstream file;
    ASSERT(array.save(file, Format::Text));

    Stack stack;
    stack.push("старое значение");
    EXPECT(!stack.load(file, Format::Text));
    string top;
    ASSERT(stack.peek(top));
    EXPECT(top == "старое значение");
}

}

void runSerializationTests(TestRunner& test) {
    test.run("Serialization.LinearStructuresBinary", [](TestRunner& current) {
        linearFiles(current, Format::Binary);
    });
    test.run("Serialization.LinearStructuresText", [](TestRunner& current) {
        linearFiles(current, Format::Text);
    });
    test.run("Serialization.TreeShapeBinary", [](TestRunner& current) {
        treeFiles(current, Format::Binary);
    });
    test.run("Serialization.TreeShapeText", [](TestRunner& current) {
        treeFiles(current, Format::Text);
    });
    test.run("Serialization.HashTablesBinary", [](TestRunner& current) {
        hashFiles(current, Format::Binary);
    });
    test.run("Serialization.HashTablesText", [](TestRunner& current) {
        hashFiles(current, Format::Text);
    });
    test.run("Serialization.BadInput", invalidFile);
    test.run("Serialization.EmptyAndSpacedStrings", binaryArray);
    test.run("Serialization.WrongStructureType", wrongStructure);
}
