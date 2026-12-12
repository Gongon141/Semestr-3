#include "maze.h"
#include <queue>

namespace maze_core {

// Четыре направления: вправо, влево, вниз, вверх
static const int DIRS[4][2] = {{0, 1}, {0, -1}, {1, 0}, {-1, 0}};

Maze::Maze(std::size_t rows, std::size_t cols)
    : rows_(rows), cols_(cols), cells_(rows * cols) {}

std::size_t Maze::getRows() const { return rows_; }
std::size_t Maze::getCols() const { return cols_; }

bool Maze::inside(Pos p) const {
    return p.row < rows_ && p.col < cols_;
}

std::size_t Maze::index(Pos p) const {
    return p.row * cols_ + p.col;
}

Cell& Maze::at(Pos p) {
    return cells_[index(p)];
}

const Cell& Maze::at(Pos p) const {
    return cells_[index(p)];
}

bool Maze::hasWall(Pos p, int dr, int dc) const {
    if (!inside(p)) return true;

    long r = static_cast<long>(p.row) + dr;
    long c = static_cast<long>(p.col) + dc;

    // Вышли за край лабиринта — там всегда стена
    if (r < 0 || c < 0 || static_cast<std::size_t>(r) >= rows_ ||
        static_cast<std::size_t>(c) >= cols_) {
        return true;
    }

    Pos nb(static_cast<std::size_t>(r), static_cast<std::size_t>(c));

    // Смотрим, в какой клетке хранится нужная стена.
    // Правая стена клетки p — это её wallRight,
    // левая стена клетки p — это wallRight клетки слева (nb).
    if (dr == 0 && dc == 1) return at(p).wallRight;
    if (dr == 0 && dc == -1) return at(nb).wallRight;
    if (dr == 1 && dc == 0) return at(p).wallBottom;
    return at(nb).wallBottom; // стена сверху — это wallBottom клетки сверху
}

void Maze::setWall(Pos p, int dr, int dc, bool value) {
    if (!inside(p)) return;

    // Ставим/убираем стену в нужной клетке.
    // Для левой и верхней стен меняем wallRight/wallBottom у соседа.
    if (dr == 0 && dc == 1) {
        at(p).wallRight = value;
    } else if (dr == 0 && dc == -1) {
        if (p.col > 0) at(Pos(p.row, p.col - 1)).wallRight = value;
    } else if (dr == 1 && dc == 0) {
        at(p).wallBottom = value;
    } else if (dr == -1 && dc == 0) {
        if (p.row > 0) at(Pos(p.row - 1, p.col)).wallBottom = value;
    }
}

std::vector<Pos> Maze::neighbors(Pos p) const {
    std::vector<Pos> res;
    for (const auto& d : DIRS) {
        if (!hasWall(p, d[0], d[1])) {
            res.emplace_back(
                static_cast<std::size_t>(static_cast<long>(p.row) + d[0]),
                static_cast<std::size_t>(static_cast<long>(p.col) + d[1])
            );
        }
    }
    return res;
}

bool Maze::isPerfect() const {
    if (rows_ == 0 || cols_ == 0) return false;

    // 1. Из клетки (0,0) должно быть достижимо ровно rows*cols клеток.
    //    Если меньше — есть изолированные области.
    std::vector<bool> visited(rows_ * cols_, false);
    std::queue<Pos> q;
    q.push(Pos(0, 0));
    visited[0] = true;
    std::size_t cnt = 1;

    while (!q.empty()) {
        Pos cur = q.front();
        q.pop();
        for (Pos nb : neighbors(cur)) {
            if (!visited[index(nb)]) {
                visited[index(nb)] = true;
                ++cnt;
                q.push(nb);
            }
        }
    }

    if (cnt != rows_ * cols_) return false;

    // 2. В дереве из N вершин ровно N-1 рёбер.
    //    Считаем количество проходов (отсутствующих стен) — должно быть N-1.
    //    Если больше — есть циклы.
    std::size_t openings = 0;
    for (std::size_t r = 0; r < rows_; ++r) {
        for (std::size_t c = 0; c < cols_; ++c) {
            Pos p(r, c);
            if (c + 1 < cols_ && !hasWall(p, 0, 1)) ++openings;
            if (r + 1 < rows_ && !hasWall(p, 1, 0)) ++openings;
        }
    }

    return openings == rows_ * cols_ - 1;
}

} // namespace maze_core