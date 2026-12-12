#include "app.h"
#include <iostream>

namespace application {

MazeApp::MazeApp(std::size_t rows, std::size_t cols, std::uint32_t seed,
                 const std::string& genName, const std::string& finderName)
    : rows_(rows), cols_(cols), seed_(seed), genName_(genName), finderName_(finderName),
      maze_(1, 1) {
    // Подбираем размер клетки так, чтобы окно было не меньше 300x300,
    // но и не огромным на мелких лабиринтах (максимум 60 пикселей на клетку)
    std::uint32_t margin = 10;
    std::uint32_t cell = std::max(
        (300u - 2 * margin) / static_cast<std::uint32_t>(rows),
        (300u - 2 * margin) / static_cast<std::uint32_t>(cols)
    );
    cell = std::min(cell, 60u);

    renderer_ = std::make_unique<rendering::SfmlRenderer>(cell, margin);
    generator_ = maze_core::GeneratorFactory::create(genName_, seed_);
    finder_ = pathfinding::FinderFactory::create(finderName_);

    if (!generator_ || !finder_) {
        std::cerr << "Неизвестное имя генератора или поисковика\n";
        return;
    }

    regenerate(seed_);
}

void MazeApp::regenerate(std::uint32_t newSeed) {
    seed_ = newSeed;
    maze_ = generator_->generate(rows_, cols_);
    start_.reset();
    goal_.reset();
    path_.clear();
}

void MazeApp::solve() {
    if (!start_ || !goal_) return;
    auto res = finder_->find(maze_, *start_, *goal_);
    path_ = res ? *res : pathfinding::Path{};
}

int MazeApp::run() {
    if (!generator_ || !finder_) return 1;

    // Размер окна: поле + отступы с двух сторон
    std::uint32_t w = renderer_->getMarginPx() * 2 + renderer_->getCellPx() * cols_;
    std::uint32_t h = renderer_->getMarginPx() * 2 + renderer_->getCellPx() * rows_;

    sf::RenderWindow window(sf::VideoMode(w, h), "Lab 5: Maze (Eller)");

    while (window.isOpen()) {
        sf::Event ev;
        while (window.pollEvent(ev)) {
            if (ev.type == sf::Event::Closed) {
                window.close();
            }
            else if (ev.type == sf::Event::MouseButtonPressed) {
                auto cell = renderer_->toCell(maze_,
                    sf::Vector2i(ev.mouseButton.x, ev.mouseButton.y));
                if (!cell) continue;

                if (ev.mouseButton.button == sf::Mouse::Left) {
                    // ЛКМ — выбрать точку старта
                    start_ = cell;
                    goal_.reset();
                    path_.clear();
                }
                else if (ev.mouseButton.button == sf::Mouse::Right) {
                    // ПКМ — выбрать точку финиша и сразу найти путь
                    goal_ = cell;
                    solve();
                }
            }
            else if (ev.type == sf::Event::KeyPressed) {
                if (ev.key.code == sf::Keyboard::Escape) {
                    window.close();
                }
                else if (ev.key.code == sf::Keyboard::N) {
                    // N — новый лабиринт с seed+1 (воспроизводимо)
                    regenerate(seed_ + 1);
                }
                else if (ev.key.code == sf::Keyboard::G) {
                    // G — совсем случайный seed
                    regenerate(std::random_device{}());
                }
                else if (ev.key.code == sf::Keyboard::B) {
                    // B — переключиться на BFS
                    finder_ = pathfinding::FinderFactory::create("bfs");
                    solve();
                }
                else if (ev.key.code == sf::Keyboard::D) {
                    // D — переключиться на DFS
                    finder_ = pathfinding::FinderFactory::create("dfs");
                    solve();
                }
            }
        }

        renderer_->draw(window, maze_, path_, start_, goal_);
    }

    return 0;
}

} // namespace application