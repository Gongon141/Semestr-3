#include "DoublyList.h"

using namespace std;

DoublyList::DoublyList() {
    head = nullptr;
    tail = nullptr;
}

DoublyList::~DoublyList() {
    // Все узлы были созданы через new, поэтому удаляем их вручную.
    while (head != nullptr) {
        Node* node = head;
        head = head->next;
        delete node;
    }
}

void DoublyList::removeNode(Node* node) {
    // Соседи удаляемого узла начинают указывать друг на друга.
    if (node->previous == nullptr) {
        head = node->next;
    } else {
        node->previous->next = node->next;
    }

    if (node->next == nullptr) {
        tail = node->previous;
    } else {
        node->next->previous = node->previous;
    }

    delete node;
}

void DoublyList::pushFront(const string& value) {
    // Новый узел не имеет предыдущего элемента.
    Node* node = new Node{value, nullptr, head};
    if (head != nullptr) {
        head->previous = node;
    } else {
        tail = node;
    }
    head = node;
}
