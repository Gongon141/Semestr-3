#include "Stack.h"

using namespace std;

Stack::Stack() {
    top = nullptr;
}

Stack::~Stack() {
    // Снимаем узлы по одному и освобождаем память стека.
    while (top != nullptr) {
        Node* node = top;
        top = top->next;
        delete node;
    }
}

void Stack::push(const string& value) {
    // Добавление всегда происходит в вершину за O(1).
    top = new Node{value, top};
}

bool Stack::pop(string& value) {
    // Удаляется только вершина. Это операция O(1).
    if (top == nullptr) {
        return false;
    }

    Node* node = top;
    value = node->value;
    top = top->next;
    delete node;
    return true;
}

bool Stack::peek(string& value) const {
    if (top == nullptr) {
        return false;
    }
    value = top->value;
    return true;
}

