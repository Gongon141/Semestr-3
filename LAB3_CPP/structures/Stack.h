#pragma once

#include "Serialization.h"

#include <string>
#include <iosfwd>

using namespace std;

// Стек работает по принципу LIFO: последний вошёл, первый вышел.
class Stack {
private:
    struct Node {
        string value;
        Node* next;
    };

    Node* top; // Указатель на вершину стека.

public:
    Stack();
    ~Stack();
    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;

    void push(const string& value);
    bool pop(string& value);
    bool peek(string& value) const;
    void print(ostream& output) const;

    bool save(ostream& output, Format format) const;
    bool load(istream& input, Format format);
};
