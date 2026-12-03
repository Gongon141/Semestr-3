#pragma once

#include "SinglyList.h"

#include <cstddef>
#include <memory>
#include <string>

using namespace std;

class Set {
private:
    // Каждая ячейка хеш-таблицы хранит свой односвязный список строк.
    using Bucket = SinglyList<string>;
    size_t bucketCount = 8;
    unique_ptr<Bucket[]> buckets;
    size_t elementCount = 0;

    void grow();

public:
    Set();
    bool contains(const string& value) const;
    bool add(const string& value);
    bool remove(const string& value);
    size_t size() const;
    size_t countCommon(const Set& other) const;
};
