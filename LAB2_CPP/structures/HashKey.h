#pragma once

#include <cstdint>
#include <string>

using namespace std;

// Обрабатываем строку по одному байту. Начальное значение seed позволяет
// получить два разных места для одного ключа в методе кукушки.
inline uint64_t hashKey(const string& key, uint64_t seed) {
    uint64_t hash = 14695981039346656037ULL ^ seed;
    for (unsigned char letter : key) {
        hash ^= letter;
        hash *= 1099511628211ULL;
    }
    // Перемешиваем биты, чтобы близкие ключи лучше распределялись по ячейкам.
    hash ^= hash >> 33;
    hash *= 0xff51afd7ed558ccdULL;
    hash ^= hash >> 33;
    hash *= 0xc4ceb9fe1a85ec53ULL;
    return hash ^ (hash >> 33);
}
