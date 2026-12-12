#ifndef MAZE_H
#define MAZE_H

#include <cstddef>
#include <vector>

// Пространство имён maze_core — нужно, потому что Maze и Pos используются
// в других модулях (pathfinding, rendering, app)
namespace maze_core {

// Клетка лабиринта. Храним только правую и нижнюю стену:
// верхняя и левая всегда выводятся из соседей, а границы лабиринта — из краёв.
struct Cell {
    bool wallRight = true;  // стена справа от клетки
    bool wallBottom = true; // стена снизу от клетки
};

// Позиция клетки в лабиринте: row — строка, col — столбец (нумерация с нуля)
struct Pos {
    std::size_t row = 0;
    std::size_t col = 0;

    Pos() = default;
    Pos(std::size_t r, std::size_t c) : row(r), col(c) {}
};

// Сам лабиринт: прямоугольник клеток и стены между ними.
// Все операции работы со стенами инкапсулированы — снаружи нельзя случайно
// сломать структуру, только через методы hasWall/setWall.
class Maze {
public:
    // Создать пустой лабиринт заданного размера (все стены на месте)
    Maze(std::size_t rows, std::size_t cols);

    std::size_t getRows() const;
    std::size_t getCols() const;

    // Проверка, что позиция внутри лабиринта
    bool inside(Pos p) const;

    // Есть ли стена между клеткой p и соседом в направлении (dr, dc).
    // За краем лабиринта стена всегда есть.
    bool hasWall(Pos p, int dr, int dc) const;

    // Поставить или убрать стену между p и соседом в направлении (dr, dc)
    void setWall(Pos p, int dr, int dc, bool value);

    // Вернуть список соседей, куда можно пройти без стен
    std::vector<Pos> neighbors(Pos p) const;

    // Проверить, что лабиринт идеальный: все клетки связаны и циклов нет.
    // Идеальный лабиринт из N клеток имеет ровно N-1 проходов.
    bool isPerfect() const;

private:
    std::size_t rows_;
    std::size_t cols_;
    std::vector<Cell> cells_; // клетки хранятся построчно: индекс = row * cols + col

    // Перевести позицию в индекс в массиве cells_
    std::size_t index(Pos p) const;

    // Доступ к клетке по позиции (обычная и константная версии)
    Cell& at(Pos p);
    const Cell& at(Pos p) const;
};

} // namespace maze_core

#endif