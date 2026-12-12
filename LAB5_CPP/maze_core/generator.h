#ifndef GENERATOR_H
#define GENERATOR_H

#include <cstdint>
#include <memory>
#include <random>
#include <string>
#include <vector>
#include "maze.h"

namespace maze_core {

// Абстрактный генератор лабиринтов.
// Метод generate() — шаблонный метод: он фиксирует последовательность шагов
// алгоритма Эллера, а конкретные шаги делают наследники.
// Это паттерн "Шаблонный метод" — алгоритм не дублируется в каждом наследнике.
class MazeGenerator {
public:
    // seed = 0 означает настоящую случайность (через random_device)
    explicit MazeGenerator(std::uint32_t seed);
    virtual ~MazeGenerator() = default;

    // Построить лабиринт заданного размера
    Maze generate(std::size_t rows, std::size_t cols);

protected:
    // Шаг 2 алгоритма Эллера: клетки без множества получают своё уникальное множество
    virtual void assignSets(std::vector<int>& sets) = 0;

    // Шаг 3: создать правые границы и объединить множества там, где границы нет
    virtual void carveRight(Maze& maze, std::size_t row, std::vector<int>& sets) = 0;

    // Шаг 4: создать нижние границы, гарантируя что каждое множество имеет выход вниз
    virtual void carveBottom(Maze& maze, std::size_t row, std::vector<int>& sets) = 0;

    // Шаг 5.2: обработать последнюю строку — все множества сливаются в одно
    virtual void finishLastRow(Maze& maze, std::size_t row, std::vector<int>& sets) = 0;

    std::mt19937 rng; // генератор случайных чисел

protected:
    // Счётчик идентификаторов множеств (protected, чтобы наследник мог использовать)
    int nextSetId_ = 1;

    // Слить все клетки с id == oldId в множество newId
    // protected, чтобы наследник мог вызывать при объединении множеств
    static void mergeSets(std::vector<int>& sets, int oldId, int newId);
};

// Конкретный генератор по алгоритму Эллера.
// Алгоритм идёт построчно сверху вниз, хранит только одну строку множеств —
// поэтому память O(cols), а не O(rows*cols).
class EllerGenerator : public MazeGenerator {
public:
    explicit EllerGenerator(std::uint32_t seed);

protected:
    void assignSets(std::vector<int>& sets) override;
    void carveRight(Maze& maze, std::size_t row, std::vector<int>& sets) override;
    void carveBottom(Maze& maze, std::size_t row, std::vector<int>& sets) override;
    void finishLastRow(Maze& maze, std::size_t row, std::vector<int>& sets) override;
};

// Фабрика генераторов: по имени создаёт нужный объект.
// Паттерн "Фабрика" — клиент не знает о конкретных классах наследниках.
class GeneratorFactory {
public:
    static std::unique_ptr<MazeGenerator> create(const std::string& name, std::uint32_t seed);
    static std::vector<std::string> names();
};

} // namespace maze_core

#endif