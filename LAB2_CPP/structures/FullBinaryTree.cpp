#include "FullBinaryTree.h"

#include <algorithm>
#include <iostream>

using namespace std;

FullBinaryTree::FullBinaryTree() {
    root = nullptr;
}

FullBinaryTree::~FullBinaryTree() {
    clear(root);
}

void FullBinaryTree::clear(Node* node) {
    // Обход postorder: сначала удаляем детей, затем сам узел.
    if (node == nullptr) {
        return;
    }
    clear(node->left);
    clear(node->right);
    delete node;
}

FullBinaryTree::Node* FullBinaryTree::findNode(Node* node,
                                               const string& value) const {
    // Прямой обход: корень, левое поддерево, правое поддерево.
    if (node == nullptr || node->value == value) {
        return node;
    }

    Node* found = findNode(node->left, value);
    if (found != nullptr) {
        return found;
    }
    return findNode(node->right, value);
}

int FullBinaryTree::height(Node* node) const {
    // Высота равна единице плюс максимум высот двух поддеревьев.
    if (node == nullptr) {
        return 0;
    }

    int leftHeight = height(node->left);
    int rightHeight = height(node->right);
    return 1 + max(leftHeight, rightHeight);
}

bool FullBinaryTree::insertAtLevel(Node* node,
                                   int level,
                                   const string& value) {
    if (node == nullptr) {
        return false;
    }

    if (level == 1) {
        // Сначала заполняем левую ветвь, затем правую.
        if (node->left == nullptr) {
            node->left = new Node{value, nullptr, nullptr};
            return true;
        }
        if (node->right == nullptr) {
            node->right = new Node{value, nullptr, nullptr};
            return true;
        }
        return false;
    }

    if (insertAtLevel(node->left, level - 1, value)) {
        return true;
    }
    return insertAtLevel(node->right, level - 1, value);
}

void FullBinaryTree::insert(const string& value) {
    if (root == nullptr) {
        root = new Node{value, nullptr, nullptr};
        return;
    }

    // Просматриваем уровни сверху вниз и вставляем в первое свободное место.
    int treeHeight = height(root);
    for (int level = 1; level <= treeHeight; level++) {
        if (insertAtLevel(root, level, value)) {
            return;
        }
    }
}

bool FullBinaryTree::addChildren(const string& parent,
                                 const string& leftValue,
                                 const string& rightValue) {
    Node* node = findNode(root, parent);

    // Пару можно добавить только существующему листу.
    if (node == nullptr || node->left != nullptr || node->right != nullptr) {
        return false;
    }

    node->left = new Node{leftValue, nullptr, nullptr};
    node->right = new Node{rightValue, nullptr, nullptr};
    return true;
}

bool FullBinaryTree::removeLastLeaf(Node*& node, int level, Node* target) {
    if (node == nullptr) {
        return false;
    }

    // На самом глубоком уровне каждый узел — лист.
    if (level == 1) {
        if (node != target) {
            target->value.swap(node->value);
        }
        delete node;
        node = nullptr;
        return true;
    }

    // Идём справа налево, чтобы снять крайний правый лист этого уровня.
    if (removeLastLeaf(node->right, level - 1, target)) {
        return true;
    }
    return removeLastLeaf(node->left, level - 1, target);
}

bool FullBinaryTree::remove(const string& value) {
    Node* target = findNode(root, value);
    if (target == nullptr) {
        return false;
    }

    return removeLastLeaf(root, height(root), target);
}

bool FullBinaryTree::contains(const string& value) const {
    return findNode(root, value) != nullptr;
}

bool FullBinaryTree::isFull(Node* node) const {
    // Пустая ветвь и лист удовлетворяют условию Full.
    if (node == nullptr) {
        return true;
    }

    if (node->left == nullptr && node->right == nullptr) {
        return true;
    }
    // Ровно один ребёнок нарушает условие Full.
    if (node->left == nullptr || node->right == nullptr) {
        return false;
    }

    // Внутренний узел имеет двух детей, проверяем оба поддерева.
    return isFull(node->left) && isFull(node->right);
}

bool FullBinaryTree::isFull() const {
    return isFull(root);
}

void FullBinaryTree::print(Node* node, int level) const {
    if (node == nullptr) {
        return;
    }

    // Правую ветвь печатаем выше корня, левую ниже.
    print(node->right, level + 1);
    for (int i = 0; i < level; i++) {
        cout << "    ";
    }
    cout << node->value << '\n';
    print(node->left, level + 1);
}

void FullBinaryTree::print() const {
    if (root == nullptr) {
        cout << "Дерево пусто\n";
        return;
    }
    print(root, 0);
}

void FullBinaryTree::saveNode(ostream& file, Node* node) const {
    if (node == nullptr) {
        file << "#\n";
        return;
    }

    // Прямой обход и метки # позволяют восстановить точную форму дерева.
    file << node->value << '\n';
    saveNode(file, node->left);
    saveNode(file, node->right);
}

FullBinaryTree::Node* FullBinaryTree::loadNode(istream& file) {
    string value;
    if (!(file >> value) || value == "#") {
        return nullptr;
    }

    // Читаем узлы в том же порядке, в котором saveNode их записал.
    Node* node = new Node{value, nullptr, nullptr};
    node->left = loadNode(file);
    node->right = loadNode(file);
    return node;
}

bool FullBinaryTree::load(istream& file) {
    clear(root);
    root = loadNode(file);
    return !file.bad();
}

void FullBinaryTree::save(ostream& file) const {
    saveNode(file, root);
}

void FullBinaryTree::insertSearchValue(int64_t value) {
    Node* parent = nullptr;
    Node* current = root;

    // Спускаемся до свободного места и запоминаем его родителя.
    while (current != nullptr) {
        parent = current;
        int64_t currentValue = stoll(current->value);
        if (value < currentValue) {
            current = current->left;
        } else if (value > currentValue) {
            current = current->right;
        } else {
            return; // Такое число уже есть в дереве.
        }
    }

    Node* node = new Node{to_string(value), nullptr, nullptr};
    if (parent == nullptr) {
        root = node;
    } else if (value < stoll(parent->value)) {
        parent->left = node;
    } else {
        parent->right = node;
    }
}

void FullBinaryTree::printForks(const Node* node, ostream& output, bool& first) const {
    if (node == nullptr) {
        return;
    }

    // Симметричный обход дерева поиска выводит числа по возрастанию.
    printForks(node->left, output, first);
    if (node->left != nullptr && node->right != nullptr) {
        if (!first) {
            output << ' ';
        }
        output << node->value;
        first = false;
    }
    printForks(node->right, output, first);
}

void FullBinaryTree::printForks(ostream& output) const {
    bool first = true;
    printForks(root, output, first);
    output << '\n';
}
