#pragma once

#include "Serialization.h"

#include <string>
#include <iosfwd>

using namespace std;

// Обычный массив фиксированного размера.
// size хранит количество занятых ячеек, а MAX_SIZE задаёт предел.
class Array {
private:
    static const int MAX_SIZE = 200;

    string data[MAX_SIZE];
    int size;

public:
    Array();

    // Операции, которые изменяют размер, возвращают false при ошибке.
    bool pushBack(const string& value);
    bool insert(int index, const string& value);
    bool remove(int index);
    bool set(int index, const string& value);
    string get(int index) const;
    int getSize() const;
    void print(ostream& output) const;

    bool save(ostream& output, Format format) const;
    bool load(istream& input, Format format);
};
