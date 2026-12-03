#pragma once

#include <string>

using namespace std;

// T задаёт тип элемента. Список строк и список записей устроены одинаково.
template <class T = string>
class SinglyList {
public:
    struct Node {
        T value;
        Node* next;
    };

    SinglyList() = default;
    SinglyList(const SinglyList&) = delete;
    SinglyList& operator=(const SinglyList&) = delete;

    ~SinglyList() {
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

    // Поиск идёт от головы по ссылкам next.
    bool contains(const T& value) const {
        const Node* current = head;
        while (current != nullptr) {
            if (current->value == value) {
                return true;
            }
            current = current->next;
        }
        return false;
    }

    void pushFront(const T& value) {
        Node* node = new Node{value, nullptr};
        attachFront(node);
    }

    bool removeValue(const T& value) {
        Node* previous = nullptr;
        Node* current = head;
        while (current != nullptr) {
            if (current->value == value) {
                // Чтобы убрать узел, меняем ссылку у его соседа слева.
                detachAfter(previous);
                delete current;
                return true;
            }
            previous = current;
            current = current->next;
        }
        return false;
    }

    void pushBack(const T& value) {
        Node* node = new Node{value, nullptr};
        attachBack(node);
    }

    // Добавляем пустой элемент и возвращаем его для заполнения.
    T& pushBack() {
        Node* node = new Node{};
        attachBack(node);
        return node->value;
    }

    // Узел можно перенести между двумя списками вместе с его значением.
    // Это нужно, когда хеш-таблица меняет число ячеек.
    void attachFront(Node* node) {
        node->next = head;
        head = node;
        if (tail == nullptr) {
            tail = node;
        }
    }

    // Снимаем узел после previous. Если previous пуст, снимаем голову.
    Node* detachAfter(Node* previous) {
        Node* node = head;
        if (previous != nullptr) {
            node = previous->next;
        }
        if (node == nullptr) {
            return nullptr;
        }

        if (previous == nullptr) {
            head = node->next;
        } else {
            previous->next = node->next;
        }
        if (node == tail) {
            tail = previous;
        }
        node->next = nullptr;
        return node;
    }

private:
    Node* head = nullptr;
    Node* tail = nullptr;

    void attachBack(Node* node) {
        if (tail == nullptr) {
            head = node;
        } else {
            tail->next = node;
        }
        tail = node;
    }
};
