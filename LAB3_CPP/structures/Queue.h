#pragma once

#include "Serialization.h"

#include <string>
#include <iosfwd>

using namespace std;

// Очередь работает по принципу FIFO: первый вошёл, первый вышел.
class Queue {
private:
    struct Node {
        string value;
        Node* next;
    };

    Node* first; // Из этой стороны удаляем.
    Node* last;  // В эту сторону добавляем.

public:
    Queue();
    ~Queue();
    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;

    void push(const string& value);
    bool pop(string& value);
    bool peek(string& value) const;
    void print(ostream& output) const;

    bool save(ostream& output, Format format) const;
    bool load(istream& input, Format format);
};
