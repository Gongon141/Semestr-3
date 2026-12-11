#include "Stack.h"

#include <ostream>
#include <utility>

using namespace std;

Stack::Stack() {
    top = nullptr;
}

Stack::~Stack() {
    string value;
    while (pop(value)) {
    }
}

void Stack::push(const string& value) {
    // Добавление всегда происходит в вершину за O(1).
    Node* node = new Node{value, top};
    top = node;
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

void Stack::print(ostream& output) const {
    Node* current = top;
    output << "Вершина -> ";
    while (current != nullptr) {
        output << current->value << " ";
        current = current->next;
    }
    output << '\n';
}

bool Stack::save(ostream& output, Format format) const {
    DataWriter writer(output, format, "Stack");
    for (const Node* node = top; node != nullptr; node = node->next) {
        writer.item(node->value);
    }
    return writer.endSequence();
}

bool Stack::load(istream& input, Format format) {
    DataReader reader(input, format, "Stack");
    Stack loaded;
    Node* bottom = nullptr;
    string value;
    // Первый элемент файла остаётся вершиной. Остальные добавляем под ним.
    while (reader.nextItem(value)) {
        Node* node = new Node{value, nullptr};
        if (bottom == nullptr) {
            loaded.top = node;
        } else {
            bottom->next = node;
        }
        bottom = node;
    }
    if (!reader.sequenceComplete()) {
        return false;
    }
    swap(top, loaded.top);
    return true;
}
