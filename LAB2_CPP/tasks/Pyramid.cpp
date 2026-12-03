#include "../structures/Array.h"
#include "Tasks.h"

#include <cstdint>
#include <iostream>
#include <memory>
#include <stdexcept>

using namespace std;

namespace {

const int maxDimension = 1000000000;

int64_t pyramidHeight(const Array& blocks) {
    int64_t total = 0;
    int i = 0;

    // После сортировки блоки одинаковой ширины стоят рядом.
    // Из такой группы можно поставить в пирамиду только один блок.
    while (i < blocks.getSize()) {
        int width = blocks.get(i).width;
        int tallest = blocks.get(i).height;
        i++;

        while (i < blocks.getSize() && blocks.get(i).width == width) {
            if (blocks.get(i).height > tallest) {
                tallest = blocks.get(i).height;
            }
            i++;
        }
        total += tallest;
    }
    return total;
}

} // namespace

void runPyramid(istream& input, ostream& output) {
    int count;
    if (!(input >> count) || count < 1 || count > Array::MAX_SIZE) {
        throw runtime_error("ожидается количество блоков от 1 до 100000");
    }

    // В массиве до 100 000 блоков, поэтому память под него выделяем в куче.
    auto blocks = make_unique<Array>();
    for (int i = 0; i < count; i++) {
        Block block;
        if (!(input >> block.width >> block.height) ||
            block.width < 1 || block.width > maxDimension ||
            block.height < 1 || block.height > maxDimension) {
            throw runtime_error("ширина и высота блока должны быть от 1 до 10^9");
        }
        blocks->pushBack(block);
    }

    blocks->sortByWidth();
    output << pyramidHeight(*blocks) << '\n';
}
