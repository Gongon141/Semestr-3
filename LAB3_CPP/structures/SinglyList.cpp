#include "SinglyList.h"

#include <ostream>
#include <utility>

using namespace std;

SinglyList::SinglyList() {
    head = nullptr;
    tail = nullptr;
}

SinglyList::~SinglyList() {
    // Освобождаем каждый динамически созданный узел.
    while (head != nullptr) {
        Node* node = head;
        head = head->next;
        delete node;
    }
}

SinglyList::Node* SinglyList::findNode(const string& value) const {
    // Последовательно идём от головы. Поиск имеет сложность O(n).
    Node* current = head;
    while (current != nullptr) {
        if (current->value == value) {
            return current;
        }
        current = current->next;
    }
    return nullptr;
}

void SinglyList::pushFront(const string& value) {
    // Новый узел становится головой и указывает на старую голову.
    Node* node = new Node{value, head};
    head = node;
    if (tail == nullptr) {
        tail = node;
    }
}

void SinglyList::pushBack(const string& value) {
    // tail позволяет не проходить весь список при добавлении в конец.
    Node* node = new Node{value, nullptr};
    if (tail == nullptr) {
        head = node;
        tail = node;
        return;
    }
    tail->next = node;
    tail = node;
}

bool SinglyList::insertBefore(const string& key, const string& value) {
    if (head == nullptr) {
        return false;
    }
    if (head->value == key) {
        pushFront(value);
        return true;
    }

    // В односвязном списке надо найти узел перед элементом key.
    Node* current = head;
    while (current->next != nullptr) {
        if (current->next->value == key) {
            current->next = new Node{value, current->next};
            return true;
        }
        current = current->next;
    }
    return false;
}

bool SinglyList::insertAfter(const string& key, const string& value) {
    Node* node = findNode(key);
    if (node == nullptr) {
        return false;
    }

    Node* newNode = new Node{value, node->next};
    node->next = newNode;
    if (node == tail) {
        tail = newNode;
    }
    return true;
}

bool SinglyList::popFront() {
    if (head == nullptr) {
        return false;
    }

    Node* node = head;
    head = head->next;
    delete node;
    if (head == nullptr) {
        tail = nullptr;
    }
    return true;
}

bool SinglyList::popBack() {
    if (head == nullptr) {
        return false;
    }
    if (head == tail) {
        return popFront();
    }

    // У tail нет ссылки назад, поэтому ищем предпоследний узел: O(n).
    Node* current = head;
    while (current->next != tail) {
        current = current->next;
    }

    delete tail;
    tail = current;
    tail->next = nullptr;
    return true;
}

bool SinglyList::removeBefore(const string& key) {
    if (head == nullptr || head->value == key) {
        return false;
    }
    if (head->next != nullptr && head->next->value == key) {
        return popFront();
    }

    Node* current = head;
    while (current->next != nullptr && current->next->next != nullptr) {
        if (current->next->next->value == key) {
            Node* node = current->next;
            current->next = node->next;
            delete node;
            return true;
        }
        current = current->next;
    }
    return false;
}

bool SinglyList::removeAfter(const string& key) {
    Node* node = findNode(key);
    if (node == nullptr || node->next == nullptr) {
        return false;
    }

    Node* removed = node->next;
    node->next = removed->next;
    if (removed == tail) {
        tail = node;
    }
    delete removed;
    return true;
}

bool SinglyList::removeValue(const string& value) {
    if (head == nullptr) {
        return false;
    }
    if (head->value == value) {
        return popFront();
    }

    Node* current = head;
    while (current->next != nullptr) {
        if (current->next->value == value) {
            Node* node = current->next;
            current->next = node->next;
            if (node == tail) {
                tail = current;
            }
            delete node;
            return true;
        }
        current = current->next;
    }
    return false;
}

bool SinglyList::get(int index, string& value) const {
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

bool SinglyList::contains(const string& value) const {
    return findNode(value) != nullptr;
}

void SinglyList::print(ostream& output) const {
    Node* current = head;
    output << "[ ";
    while (current != nullptr) {
        output << current->value << " ";
        current = current->next;
    }
    output << "]\n";
}

void SinglyList::printReverseNode(const Node* node, ostream& output) const {
    // Сначала рекурсия доходит до хвоста, затем печатает при возврате.
    if (node == nullptr) {
        return;
    }
    printReverseNode(node->next, output);
    output << node->value << " ";
}

void SinglyList::printReverse(ostream& output) const {
    output << "[ ";
    printReverseNode(head, output);
    output << "]\n";
}

bool SinglyList::save(ostream& output, Format format) const {
    DataWriter writer(output, format, "SinglyList");
    for (const Node* node = head; node != nullptr; node = node->next) {
        writer.item(node->value);
    }
    return writer.endSequence();
}

bool SinglyList::load(istream& input, Format format) {
    DataReader reader(input, format, "SinglyList");
    SinglyList loaded;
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
