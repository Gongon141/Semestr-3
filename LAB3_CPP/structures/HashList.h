#pragma once

// Односвязный список для пар с одинаковым индексом в хеш-таблице.
template <class T>
class HashList {
public:
    struct Node {
        T value;
        Node* next;
    };

    HashList() = default;
    HashList(const HashList&) = delete;
    HashList& operator=(const HashList&) = delete;

    ~HashList() {
        while (head != nullptr) {
            Node* node = head;
            head = head->next;
            delete node;
        }
    }

    Node* firstNode() {
        return head;
    }

    const Node* firstNode() const {
        return head;
    }

    void attachFront(Node* node) {
        node->next = head;
        head = node;
    }

    // Вызов происходит для уже найденного узла, поэтому ссылка существует.
    Node* detachAfter(Node* previous) {
        Node* node;
        if (previous == nullptr) {
            node = head;
            head = node->next;
        } else {
            node = previous->next;
            previous->next = node->next;
        }
        node->next = nullptr;
        return node;
    }

private:
    Node* head = nullptr;
};
