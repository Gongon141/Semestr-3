#include "generator.h"
#include <map>

namespace maze_core {

MazeGenerator::MazeGenerator(std::uint32_t seed)
    : rng(seed == 0 ? std::random_device{}() : seed) {}

// Шаблонный метод: каркас алгоритма Эллера.
// Идёт построчно, на каждой строке вызывает виртуальные шаги.
// Наследник может переопределить шаги, но порядок остаётся тем же.
Maze MazeGenerator::generate(std::size_t rows, std::size_t cols) {
    Maze maze(rows, cols);
    if (rows == 0 || cols == 0) return maze;

    nextSetId_ = 1;
    // Множества клеток текущей строки. 0 означает "ещё неAssigned".
    std::vector<int> sets(cols, 0);

    for (std::size_t r = 0; r < rows; ++r) {
        // Шаг 2: каждая клетка без множества получает своё уникальное
        assignSets(sets);

        // Шаг 3: решаем, где ставить правые стены
        carveRight(maze, r, sets);

        if (r + 1 < rows) {
            // Не последняя строка — ставим нижние стены
            carveBottom(maze, r, sets);

            // Клетки с нижней границей покидают своё множество:
            // в следующей строке они получат новые (шаг 5.1.3 алгоритма)
            for (std::size_t c = 0; c < cols; ++c) {
                if (maze.hasWall(Pos(r, c), 1, 0)) sets[c] = 0;
            }
        } else {
            // Последняя строка — все множества сливаем в одно
            finishLastRow(maze, r, sets);
        }
    }

    return maze;
}

void MazeGenerator::mergeSets(std::vector<int>& sets, int oldId, int newId) {
    for (int& s : sets) {
        if (s == oldId) s = newId;
    }
}

EllerGenerator::EllerGenerator(std::uint32_t seed) : MazeGenerator(seed) {}

// Шаг 2: клетки с sets[c] == 0 получают уникальный идентификатор множества.
// Клетки, пришедшие сверху без нижней стены, уже имеют свой id — их не трогаем.
void EllerGenerator::assignSets(std::vector<int>& sets) {
    for (std::size_t c = 0; c < sets.size(); ++c) {
        if (sets[c] == 0) sets[c] = nextSetId_++;
    }
}

// Шаг 3: идём слева направо, для каждой пары соседних клеток решаем —
// ставить правую стену или нет.
// Важно: если клетки уже в одном множестве, стену ставить ОБЯЗАТЕЛЬНО,
// иначе внутри множества появится цикл (лабиринт перестанет быть идеальным).
void EllerGenerator::carveRight(Maze& maze, std::size_t row, std::vector<int>& sets) {
    std::size_t cols = maze.getCols();
    std::uniform_int_distribution<int> coin(0, 1);

    for (std::size_t c = 0; c + 1 < cols; ++c) {
        Pos cur(row, c);

        // Клетки одного множества обязаны быть разделены стеной
        if (sets[c] == sets[c + 1]) {
            maze.setWall(cur, 0, 1, true);
            continue;
        }

        // Случайно решаем: 1 — ставим стену, 0 — убираем и сливаем множества
        if (coin(rng) == 1) {
            maze.setWall(cur, 0, 1, true);
        } else {
            maze.setWall(cur, 0, 1, false);
            mergeSets(sets, sets[c + 1], sets[c]);
        }
    }
}

// Шаг 4: ставим нижние стены.
// Ключевое правило: у каждого множества должна остаться хотя бы одна клетка
// без нижней стены, иначе множество изолируется навсегда и лабиринт не будет идеальным.
void EllerGenerator::carveBottom(Maze& maze, std::size_t row, std::vector<int>& sets) {
    std::size_t cols = maze.getCols();
    std::uniform_int_distribution<int> coin(0, 1);

    // Сначала случайно ставим нижние стены всем клеткам
    for (std::size_t c = 0; c < cols; ++c) {
        maze.setWall(Pos(row, c), 1, 0, coin(rng) == 1);
    }

    // Группируем клетки по множествам
    std::map<int, std::vector<std::size_t>> bySet;
    for (std::size_t c = 0; c < cols; ++c) {
        bySet[sets[c]].push_back(c);
    }

    // Проверяем каждое множество: если у всех клеток нижняя стена есть —
    // убираем её у случайной клетки этого множества
    for (auto& [id, list] : bySet) {
        bool allClosed = true;
        for (std::size_t c : list) {
            if (!maze.hasWall(Pos(row, c), 1, 0)) {
                allClosed = false;
                break;
            }
        }

        if (allClosed) {
            std::uniform_int_distribution<std::size_t> pick(0, list.size() - 1);
            maze.setWall(Pos(row, list[pick(rng)]), 1, 0, false);
        }
    }
}

// Шаг 5.2: последняя строка.
// 1) У всех клеток должна быть нижняя стена (лабиринт заканчивается).
// 2) Все множества сливаются в одно: сносим стены между разными множествами.
void EllerGenerator::finishLastRow(Maze& maze, std::size_t row, std::vector<int>& sets) {
    std::size_t cols = maze.getCols();

    // Нижняя стена у всех клеток последней строки
    for (std::size_t c = 0; c < cols; ++c) {
        maze.setWall(Pos(row, c), 1, 0, true);
    }

    // Сносим правые стены между разными множествами, пока всё не станет одним
    for (std::size_t c = 0; c + 1 < cols; ++c) {
        if (sets[c] != sets[c + 1]) {
            maze.setWall(Pos(row, c), 0, 1, false);
            mergeSets(sets, sets[c + 1], sets[c]);
        }
    }
}

std::unique_ptr<MazeGenerator> GeneratorFactory::create(const std::string& name,
                                                        std::uint32_t seed) {
    if (name == "eller") return std::make_unique<EllerGenerator>(seed);
    return nullptr; // неизвестный генератор
}

std::vector<std::string> GeneratorFactory::names() {
    return {"eller"};
}

} // namespace maze_core