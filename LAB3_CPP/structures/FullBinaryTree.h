#pragma once

#include "Serialization.h"

#include <string>
#include <iosfwd>

using namespace std;

// Full Binary Tree: у каждого узла должно быть 0 или 2 ребёнка.
class FullBinaryTree {
private:
    struct Node {
        string value;
        Node* left;
        Node* right;
    };

    Node* root;

    void clear(Node* node);
    Node* findNode(Node* node, const string& value) const;
    bool removeLastLeaf(Node*& node, int level, Node* target);
    bool isFull(Node* node) const;
    int height(Node* node) const;
    bool insertAtLevel(Node* node, int level, const string& value);
    void print(const Node* node, int level, ostream& output) const;
    void saveNode(DataWriter& writer, const Node* node) const;
    bool loadNode(DataReader& reader, Node*& node);

public:
    FullBinaryTree();
    ~FullBinaryTree();
    FullBinaryTree(const FullBinaryTree&) = delete;
    FullBinaryTree& operator=(const FullBinaryTree&) = delete;

    // Одиночная вставка может временно нарушить свойство Full.
    void insert(const string& value);
    // Вставка сразу двух детей сохраняет свойство Full.
    bool addChildren(const string& parent,
                     const string& leftValue,
                     const string& rightValue);
    bool remove(const string& value);
    bool contains(const string& value) const;
    bool isFull() const;
    void print(ostream& output) const;

    bool save(ostream& output, Format format) const;
    bool load(istream& input, Format format);
};
