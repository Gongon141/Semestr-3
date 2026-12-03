#pragma once

// Один прямоугольный блок пирамиды. Размеры по условию помещаются в int.
struct Block {
    int width;
    int height;
};

class Array {
public:
    static const int MAX_SIZE = 100000;

    bool pushBack(const Block& block);
    const Block& get(int index) const;
    int getSize() const;
    void sortByWidth();

private:
    Block data[MAX_SIZE];
    int size = 0; // Число занятых ячеек.
    void siftDown(int root, int end);
};
