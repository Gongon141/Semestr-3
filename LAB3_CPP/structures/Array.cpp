#include "Array.h"

#include <ostream>
#include <utility>

using namespace std;

Array::Array() {
    size = 0;
}

bool Array::pushBack(const string& value) {
    // В статическом массиве нельзя выйти за границу в 200 элементов.
    if (size == MAX_SIZE) {
        return false;
    }

    data[size] = value;
    size++;
    return true;
}

bool Array::insert(int index, const string& value) {
    if (index < 0 || index > size || size == MAX_SIZE) {
        return false;
    }

    // Освобождаем нужную ячейку сдвигом элементов вправо.
    // В худшем случае сложность вставки равна O(n).
    for (int i = size; i > index; i--) {
        data[i] = data[i - 1];
    }

    data[index] = value;
    size++;
    return true;
}

bool Array::remove(int index) {
    if (index < 0 || index >= size) {
        return false;
    }

    // Закрываем пустое место сдвигом элементов влево: O(n).
    for (int i = index; i < size - 1; i++) {
        data[i] = data[i + 1];
    }

    size--;
    return true;
}

bool Array::set(int index, const string& value) {
    if (index < 0 || index >= size) {
        return false;
    }

    data[index] = value;
    return true;
}

string Array::get(int index) const {
    // Доступ по индексу выполняется за O(1).
    if (index < 0 || index >= size) {
        return "";
    }

    return data[index];
}

int Array::getSize() const {
    return size;
}

void Array::print(ostream& output) const {
    output << "[ ";
    for (int i = 0; i < size; i++) {
        output << data[i] << " ";
    }
    output << "]\n";
}

bool Array::save(ostream& output, Format format) const {
    DataWriter writer(output, format, "Array");
    for (int i = 0; i < size; i++) {
        writer.item(data[i]);
    }
    return writer.endSequence();
}

bool Array::load(istream& input, Format format) {
    DataReader reader(input, format, "Array");
    Array loaded;
    string value;
    while (reader.nextItem(value)) {
        if (!loaded.pushBack(value)) {
            return false;
        }
    }
    if (!reader.sequenceComplete()) {
        return false;
    }
    // Данные заменяются только после успешного чтения всего файла.
    *this = move(loaded);
    return true;
}
