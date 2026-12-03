#pragma once

#include <string>

using namespace std;

// Двусвязный список. Узел хранит ссылки на соседа слева и справа.
class DoublyList {
    // Кэш хранит указатель на узел, чтобы убрать ключ из группы без поиска.
    friend class LFUCache;

private:
    struct Node {
        string value;
        Node* previous;
        Node* next;
    };

    Node* head; // Первый элемент.
    Node* tail; // Последний элемент.

    // Общий метод удаления уже найденного узла.
    void removeNode(Node* node);

public:
    DoublyList();
    ~DoublyList();

    void pushFront(const string& value);
};
