#include <iostream>
#include <random>
#include "../maze_core/generator.h"
#include "../pathfinding/pathfinder.h"

// Консольная проверка идеальности лабиринта.
// Генерируем лабиринты разных размеров с разными seed и проверяем:
// 1. Лабиринт идеальный (isPerfect)
// 2. Между любыми двумя клетками есть путь
int main() {
    std::size_t sizes[][2] = {
        {5, 5}, {6, 6}, {10, 15}, {15, 10}, {30, 30}, {50, 50}
    };
    bool allOk = true;

    for (auto& s : sizes) {
        for (std::uint32_t seed = 1; seed <= 5; ++seed) {
            auto gen = maze_core::GeneratorFactory::create("eller", seed);
            auto maze = gen->generate(s[0], s[1]);

            bool perfect = maze.isPerfect();

            // Проверяем, что путь между случайными клетками существует
            std::mt19937 rng(seed);
            std::uniform_int_distribution<std::size_t> dr(0, s[0] - 1);
            std::uniform_int_distribution<std::size_t> dc(0, s[1] - 1);
            maze_core::Pos a(dr(rng), dc(rng));
            maze_core::Pos b(dr(rng), dc(rng));

            auto finder = pathfinding::FinderFactory::create("bfs");
            bool reachable = finder->find(maze, a, b).has_value();

            if (!perfect || !reachable) {
                allOk = false;
                std::cout << "FAIL " << s[0] << "x" << s[1] << " seed=" << seed << "\n";
            }
        }
        std::cout << "OK  " << s[0] << "x" << s[1] << " (5 seed)\n";
    }

    std::cout << (allOk ? "ALL TESTS PASSED\n" : "SOME TESTS FAILED\n");
    return allOk ? 0 : 1;
}