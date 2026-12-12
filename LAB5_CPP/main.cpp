#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>
#include "app/app.h"

// Точка входа. Принимает размер лабиринта и seed через аргументы командной строки
// или спрашивает в консоли, если аргументов нет.
// Использование: ./bin/maze_app [строки] [столбцы] [seed]
int main(int argc, char** argv) {
    std::size_t rows = 0;
    std::size_t cols = 0;
    std::uint32_t seed = 0;

    if (argc >= 3) {
        rows = static_cast<std::size_t>(std::atoi(argv[1]));
        cols = static_cast<std::size_t>(std::atoi(argv[2]));
        if (argc >= 4) seed = static_cast<std::uint32_t>(std::atoi(argv[3]));
    } else {
        std::cout << "Размер лабиринта (строки столбцы): ";
        if (!(std::cin >> rows >> cols)) return 1;
        std::cout << "Seed (0 = случайный): ";
        std::cin >> seed;
    }

    if (rows < 2 || cols < 2 || rows > 200 || cols > 200) {
        std::cerr << "Размер должен быть от 2x2 до 200x200\n";
        return 1;
    }

    application::MazeApp app(rows, cols, seed);
    return app.run();
}