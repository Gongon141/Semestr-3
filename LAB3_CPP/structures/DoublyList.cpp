#include "DoublyList.h"

#include <ostream>
#include <utility>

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

DoublyList::Node* DoublyList::findNode(const string& value) const {
    // Поиск начинается с головы и в худшем случае занимает O(n).
    Node* current = head;
    while (current != nullptr) {
        if (current->value == value) {
            return current;
        }
        current = current->next;
    }
    return nullptr;
}

void DoublyList::removeNode(Node* node) {
    // Соседи удаляемого узла начинают указывать друг на друга.
    if (node->previous == nullptr) {
        head = node->next;
    }
    else node->previous->next = node->next;

    if (node->next == nullptr) {
        tail = node->previous;
    }
    else node->next->previous = node->previous;

    delete node;
}

void DoublyList::pushFront(const string& value) {
    // Новый узел не имеет предыдущего элемента.
    Node* node = new Node{value, nullptr, head};
    if (head != nullptr) {
        head->previous = node;
    }
    else tail = node;
    head = node;
}

void DoublyList::pushBack(const string& value) {
    // Новый узел не имеет следующего элемента.
    Node* node = new Node{value, tail, nullptr};
    if (tail != nullptr) {
        tail->next = node;
    }
    else head = node;
    tail = node;
}

bool DoublyList::insertBefore(const string& key, const string& value) {
    Node* node = findNode(key);
    if (node == nullptr) {
        return false;
    }
    if (node == head) {
        pushFront(value);
        return true;
    }

    Node* newNode = new Node{value, node->previous, node};
    node->previous->next = newNode;
    node->previous = newNode;
    return true;
}

bool DoublyList::insertAfter(const string& key, const string& value) {
    Node* node = findNode(key);
    if (node == nullptr) {
        return false;
    }
    if (node == tail) {
        pushBack(value);
        return true;
    }

    Node* newNode = new Node{value, node, node->next};
    node->next->previous = newNode;
    node->next = newNode;
    return true;
}

bool DoublyList::popFront() {
    if (head == nullptr) {
        return false;
    }
    removeNode(head);
    return true;
}

bool DoublyList::popBack() {
    // Здесь удаление хвоста O(1), потому что у tail есть previous.
    if (tail == nullptr) {
        return false;
    }
    removeNode(tail);
    return true;
}

bool DoublyList::removeBefore(const string& key) {
    Node* node = findNode(key);
    if (node == nullptr || node->previous == nullptr) {
        return false;
    }
    removeNode(node->previous);
    return true;
}

bool DoublyList::removeAfter(const string& key) {
    Node* node = findNode(key);
    if (node == nullptr || node->next == nullptr) {
        return false;
    }
    removeNode(node->next);
    return true;
}

bool DoublyList::removeValue(const string& value) {
    Node* node = findNode(value);
    if (node == nullptr) {
        return false;
    }
    removeNode(node);
    return true;
}

bool DoublyList::get(int index, string& value) const {
    if (index < 0) {
        return false;
    }

    // Для доступа по индексу идём от головы по ссылкам next.
    const Node* current = head;
    while (current != nullptr && index > 0) {
        current = current->next;
        --index;
    }
    if (current == nullptr) {
        return false;
    }

    value = current->value;
    return true;
}

bool DoublyList::contains(const string& value) const {
    return findNode(value) != nullptr;
}

void DoublyList::printForward(ostream& output) const {
    Node* current = head;
    output << "[ ";
    while (current != nullptr) {
        output << current->value << " ";
        current = current->next;
    }
    output << "]\n";
}

void DoublyList::printBackward(ostream& output) const {
    // Движемся от хвоста к голове по указателям previous.
    Node* current = tail;
    output << "[ ";
    while (current != nullptr) {
        output << current->value << " ";
        current = current->previous;
    }
    output << "]\n";
}

bool DoublyList::save(ostream& output, Format format) const {
    DataWriter writer(output, format, "DoublyList");
    for (const Node* node = head; node != nullptr; node = node->next) {
        writer.item(node->value);
    }
    return writer.endSequence();
}

bool DoublyList::load(istream& input, Format format) {
    DataReader reader(input, format, "DoublyList");
    DoublyList loaded;
    string value;
    while (reader.nextItem(value)) {
        loaded.pushBack(value);
    }
    if (!reader.sequenceComplete()) {
        return false;
    }
    swap(head, loaded.head);
    swap(tail, loaded.tail);
    return true;
}
