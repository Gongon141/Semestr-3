#include "Queue.h"

#include <ostream>
#include <utility>

using namespace std;

Queue::Queue() {
    first = nullptr;
    last = nullptr;
}

Queue::~Queue() {
    string value;
    while (pop(value)) {
    }
}

void Queue::push(const string& value) {
    // Новый элемент добавляется в конец очереди за O(1).
    Node* node = new Node{value, nullptr};

    if (last == nullptr) {
        first = node;
        last = node;
        return;
    }

    last->next = node;
    last = node;
}

bool Queue::pop(string& value) {
    // Первый элемент покидает очередь за O(1).
    if (first == nullptr) {
        return false;
    }

    Node* node = first;
    value = node->value;
    first = first->next;
    delete node;

    // После удаления последнего элемента оба указателя должны стать пустыми.
    if (first == nullptr) {
        last = nullptr;
    }
    return true;
}

bool Queue::peek(string& value) const {
    if (first == nullptr) {
        return false;
    }
    value = first->value;
    return true;
}

void Queue::print(ostream& output) const {
    Node* current = first;
    output << "Начало -> ";
    while (current != nullptr) {
        output << current->value << " ";
        current = current->next;
    }
    output << "<- конец\n";
}

bool Queue::save(ostream& output, Format format) const {
    DataWriter writer(output, format, "Queue");
    for (const Node* node = first; node != nullptr; node = node->next) {
        writer.item(node->value);
    }
    return writer.endSequence();
}

bool Queue::load(istream& input, Format format) {
    DataReader reader(input, format, "Queue");
    Queue loaded;
    string value;
    while (reader.nextItem(value)) {
        loaded.push(value);
    }
    if (!reader.sequenceComplete()) {
        return false;
    }
    swap(first, loaded.first);
    swap(last, loaded.last);
    return true;
}
