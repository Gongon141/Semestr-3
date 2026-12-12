#ifndef APP_H
#define APP_H

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include "../maze_core/generator.h"
#include "../maze_core/maze.h"
#include "../pathfinding/pathfinder.h"
#include "../rendering/renderer.h"

namespace application {

// Интерактивное приложение: окно SFML, клики мышью, горячие клавиши.
// Владеет лабиринтом, генератором, поисковиком и рисовальщиком.
class MazeApp {
public:
    // rows, cols — размер лабиринта, seed — зерно генератора (0 = случайное),
    // genName — имя генератора ("eller"), finderName — имя поисковика ("bfs"/"dfs")
    MazeApp(std::size_t rows, std::size_t cols, std::uint32_t seed,
            const std::string& genName = "eller",
            const std::string& finderName = "bfs");

    // Запустить главный цикл приложения; возвращает код завершения для main
    int run();

private:
    // Перегенерировать лабиринт с новым seed, сбросить путь и точки
    void regenerate(std::uint32_t newSeed);

    // Найти путь между start и goal (если обе точки выбраны)
    void solve();

    std::size_t rows_;
    std::size_t cols_;
    std::uint32_t seed_;
    std::string genName_;
    std::string finderName_;

    maze_core::Maze maze_;
    std::unique_ptr<maze_core::MazeGenerator> generator_;
    std::unique_ptr<pathfinding::PathFinder> finder_;
    std::unique_ptr<rendering::SfmlRenderer> renderer_;

    std::optional<maze_core::Pos> start_;
    std::optional<maze_core::Pos> goal_;
    pathfinding::Path path_;
};

} // namespace application

#endif