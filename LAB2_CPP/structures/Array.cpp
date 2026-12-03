#include "Array.h"

#include <stdexcept>
#include <utility>

using namespace std;

bool Array::pushBack(const Block& block) {
    if (size == MAX_SIZE) {
        return false;
    }

    data[size] = block;
    size++;
    return true;
}

const Block& Array::get(int index) const {
    if (index < 0 || index >= size) {
        throw out_of_range("индекс за пределами массива блоков");
    }
    return data[index];
}

int Array::getSize() const {
    return size;
}

// В куче ширина родителя должна быть не меньше ширины каждого ребёнка.
// end указывает на первую ячейку за пределами кучи.
void Array::siftDown(int root, int end) {
    int child = 2 * root + 1;
    while (child < end) {
        int right = child + 1;
        if (right < end && data[right].width > data[child].width) {
            child = right;
        }
        if (data[root].width >= data[child].width) {
            return;
        }

        swap(data[root], data[child]);
        root = child;
        child = 2 * root + 1;
    }
}

void Array::sortByWidth() {
    // Сначала строим кучу. Самый широкий блок оказывается в ячейке 0.
    for (int root = size / 2 - 1; root >= 0; root--) {
        siftDown(root, size);
    }

    // Переносим максимум в конец и восстанавливаем кучу в оставшейся части.
    for (int end = size - 1; end > 0; end--) {
        swap(data[0], data[end]);
        siftDown(0, end);
    }
}
