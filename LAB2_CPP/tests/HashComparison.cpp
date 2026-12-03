#include "../structures/CuckooHash.h"
#include "../structures/HashTable.h"

#include <chrono>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>

using namespace std;

namespace {

constexpr size_t keyCount = 3000;
constexpr size_t totalSlots = 8192;

// Одинаковый сценарий для обеих таблиц.
template <class Table>
void measure(ostream& output, const char* name, Table& table,
             const string keys[], const string missing[]) {
    using Clock = chrono::steady_clock;
    using Micros = chrono::duration<double, micro>;
    auto start = Clock::now();
    for (size_t i = 0; i < keyCount; ++i) {
        table.set(keys[i], static_cast<int>(i));
    }
    auto insertTime = Micros(Clock::now() - start);

    table.resetChecks();
    start = Clock::now();
    for (size_t i = 0; i < keyCount; ++i) {
        int* value = table.get(keys[i]);
        int* absent = table.get(missing[i]);
        if (value == nullptr || *value != static_cast<int>(i) || absent != nullptr) {
            throw runtime_error("хеш-таблица вернула неверный результат");
        }
    }
    auto searchTime = Micros(Clock::now() - start);
    double checksPerQuery = static_cast<double>(table.checks()) / (2 * keyCount);
    output << fixed << setprecision(3)
           << name << ": вставка " << insertTime.count() << " мкс, поиск " << searchTime.count()
           << " мкс, сравнений ключей на запрос " << checksPerQuery << '\n';

    table.set(keys[0], -1);
    int* value = table.get(keys[0]);
    if (value == nullptr || *value != -1) {
        throw runtime_error("ошибка обновления в хеш-таблице");
    }
    bool removed = table.remove(keys[0]);
    if (!removed || table.get(keys[0]) != nullptr) {
        throw runtime_error("ошибка обновления или удаления в хеш-таблице");
    }
}

void runHashComparison(ostream& output) {
    string keys[keyCount];
    string missing[keyCount];
    // Одни и те же ключи и запросы нужны для сравнения в одинаковых условиях.
    mt19937 random(42);
    for (size_t i = 0; i < keyCount; ++i) {
        keys[i] = to_string(random()) + ":" + to_string(i);
        missing[i] = "нет:" + to_string(i);
    }
    ChainedHash<int> chains(totalSlots);
    CuckooHash cuckoo(totalSlots / 2);
    output << "Начальных ячеек: " << totalSlots << ", ключей: " << keyCount
           << ". Поисков: " << 2 * keyCount << " (половина успешных).\n";
    measure(output, "Цепочки", chains, keys, missing);
    measure(output, "Кукушка", cuckoo, keys, missing);
    output << "Перестроений у кукушки: " << cuckoo.rebuilds() << '\n';
}

} // namespace

int main() {
    try {
        runHashComparison(cout);
    } catch (const exception& error) {
        cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
