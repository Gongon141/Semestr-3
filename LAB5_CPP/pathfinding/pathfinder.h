#ifndef PATHFINDER_H
#define PATHFINDER_H

#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "../maze_core/maze.h"

namespace pathfinding {

// Тип для пути — последовательность клеток от старта до финиша
using Path = std::vector<maze_core::Pos>;

// Абстрактный поисковик пути (паттерн "Стратегия").
// Конкретные алгоритмы (BFS, DFS) реализуют этот интерфейс —
// приложение может менять алгоритм на лету, не зная деталей.
class PathFinder {
public:
    virtual ~PathFinder() = default;

    // Найти путь от start до goal в лабиринте maze.
    // Возвращает путь или nullopt, если пути нет.
    virtual std::optional<Path> find(const maze_core::Maze& maze,
                                     maze_core::Pos start,
                                     maze_core::Pos goal) const = 0;

    // Название алгоритма (для отображения в интерфейсе)
    virtual std::string name() const = 0;
};

// Поиск в ширину (BFS).
// Гарантированно находит кратчайший путь в лабиринте без весов.
class BfsFinder : public PathFinder {
public:
    std::optional<Path> find(const maze_core::Maze& maze,
                             maze_core::Pos start,
                             maze_core::Pos goal) const override;
    std::string name() const override { return "bfs"; }
};

// Поиск в глубину (DFS).
// В идеальном лабиринте путь единственный, поэтому DFS тоже найдёт его,
// но не обязательно кратчайший (в общем случае).
class DfsFinder : public PathFinder {
public:
    std::optional<Path> find(const maze_core::Maze& maze,
                             maze_core::Pos start,
                             maze_core::Pos goal) const override;
    std::string name() const override { return "dfs"; }
};

// Фабрика поисковиков: создаёт нужный алгоритм по имени
class FinderFactory {
public:
    static std::unique_ptr<PathFinder> create(const std::string& name);
};

} // namespace pathfinding

#endif