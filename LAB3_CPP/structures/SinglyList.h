#pragma once

#include "Serialization.h"

#include <string>
#include <iosfwd>

using namespace std;

// Односвязный список. Каждый узел знает только следующий узел.
class SinglyList {
private:
    struct Node {
        string value;
        Node* next;
    };

    Node* head; // Первый элемент.
    Node* tail; // Последний элемент.

    Node* findNode(const string& value) const;
    void printReverseNode(const Node* node, ostream& output) const;

public:
    SinglyList();
    ~SinglyList();
    SinglyList(const SinglyList&) = delete;
    SinglyList& operator=(const SinglyList&) = delete;

    // Четыре способа вставки: в начало, в конец, до и после элемента.
    void pushFront(const string& value);
    void pushBack(const string& value);
    bool insertBefore(const string& key, const string& value);
    bool insertAfter(const string& key, const string& value);
    // Четыре способа удаления: из начала, из конца, до и после элемента.
    bool popFront();
    bool popBack();
    bool removeBefore(const string& key);
    bool removeAfter(const string& key);
    bool removeValue(const string& value);
    bool contains(const string& value) const;
    bool get(int index, string& value) const;
    void print(ostream& output) const;
    void printReverse(ostream& output) const;

    bool save(ostream& output, Format format) const;
    bool load(istream& input, Format format);
};
