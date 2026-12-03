#include "Set.h"
#include "HashKey.h"

using namespace std;

Set::Set() {
    buckets = make_unique<Bucket[]>(bucketCount);
}

bool Set::contains(const string& value) const {
    // Хеш выбирает ячейку. Внутри неё ищем строку обычным методом списка.
    size_t index = hashKey(value, 0) % bucketCount;
    return buckets[index].contains(value);
}

bool Set::add(const string& value) {
    if (contains(value)) {
        return false;
    }

    // Держим списки короткими. При заполнении на 3/4 удваиваем число ячеек.
    if (elementCount >= bucketCount * 3 / 4) {
        grow();
    }
    size_t index = hashKey(value, 0) % bucketCount;
    buckets[index].pushFront(value);
    elementCount++;
    return true;
}

bool Set::remove(const string& value) {
    size_t index = hashKey(value, 0) % bucketCount;
    if (!buckets[index].removeValue(value)) {
        return false;
    }
    elementCount--;
    return true;
}

size_t Set::size() const {
    return elementCount;
}

size_t Set::countCommon(const Set& other) const {
    size_t count = 0;
    // Обходим ячейки этого множества. Каждое значение в них уже уникально.
    for (size_t i = 0; i < bucketCount; i++) {
        const Bucket::Node* node = buckets[i].firstNode();
        while (node != nullptr) {
            if (other.contains(node->value)) {
                count++;
            }
            node = node->next;
        }
    }
    return count;
}

void Set::grow() {
    size_t newCount = bucketCount * 2;
    auto newBuckets = make_unique<Bucket[]>(newCount);

    // Делитель изменился, поэтому вычисляем заново ячейку каждого элемента.
    for (size_t i = 0; i < bucketCount; i++) {
        const Bucket::Node* node = buckets[i].firstNode();
        while (node != nullptr) {
            size_t index = hashKey(node->value, 0) % newCount;
            newBuckets[index].pushFront(node->value);
            node = node->next;
        }
    }
    buckets.swap(newBuckets);
    bucketCount = newCount;
}
