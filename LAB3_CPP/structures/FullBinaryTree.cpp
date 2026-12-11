#include "FullBinaryTree.h"

#include <memory>
#include <ostream>
#include <utility>

using namespace std;

FullBinaryTree::FullBinaryTree() {
    root = nullptr;
}

FullBinaryTree::~FullBinaryTree() {
    clear(root);
}

void FullBinaryTree::clear(Node* node) {
    // Сначала удаляем дочерние узлы, затем их родителя.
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
    return 1 + (leftHeight > rightHeight ? leftHeight : rightHeight);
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

    auto left = make_unique<Node>(Node{leftValue, nullptr, nullptr});
    auto right = make_unique<Node>(Node{rightValue, nullptr, nullptr});
    node->left = left.release();
    node->right = right.release();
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

void FullBinaryTree::print(const Node* node, int level, ostream& output) const {
    if (node == nullptr) {
        return;
    }

    // Правую ветвь печатаем выше корня, левую ниже.
    print(node->right, level + 1, output);
    for (int i = 0; i < level; i++) {
        output << "    ";
    }
    output << node->value << '\n';
    print(node->left, level + 1, output);
}

void FullBinaryTree::print(ostream& output) const {
    if (root == nullptr) {
        output << "Дерево пусто\n";
        return;
    }
    print(root, 0, output);
}

void FullBinaryTree::saveNode(DataWriter& writer, const Node* node) const {
    if (node == nullptr) {
        writer.number(0);
        return;
    }
    // Маркер пустой ветви нужен для восстановления формы дерева.
    writer.item(node->value);
    saveNode(writer, node->left);
    saveNode(writer, node->right);
}

bool FullBinaryTree::loadNode(DataReader& reader, Node*& node) {
    uint32_t marker;
    if (!reader.number(marker)) {
        return false;
    }
    if (marker == 0) {
        return true;
    }

    string value;
    if (marker != 1 || !reader.read(value)) {
        return false;
    }
    node = new Node{move(value), nullptr, nullptr};
    return loadNode(reader, node->left) && loadNode(reader, node->right);
}

bool FullBinaryTree::save(ostream& output, Format format) const {
    DataWriter writer(output, format, "FullBinaryTree");
    saveNode(writer, root);
    return writer.good();
}

bool FullBinaryTree::load(istream& input, Format format) {
    DataReader reader(input, format, "FullBinaryTree");
    FullBinaryTree loaded;
    if (!loadNode(reader, loaded.root) || !reader.atEnd()) {
        return false;
    }
    swap(root, loaded.root);
    return true;
}
