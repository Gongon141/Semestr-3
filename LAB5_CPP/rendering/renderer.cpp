#include "renderer.h"
#include <algorithm>

namespace rendering {

SfmlRenderer::SfmlRenderer(std::uint32_t cellPx, std::uint32_t marginPx)
    : cellPx_(cellPx), marginPx_(marginPx) {}

sf::Vector2f SfmlRenderer::center(maze_core::Pos p) const {
    return sf::Vector2f(
        marginPx_ + (p.col + 0.5f) * cellPx_,
        marginPx_ + (p.row + 0.5f) * cellPx_
    );
}

// Рисуем стену как прямоугольник. Стены всегда горизонтальные или вертикальные,
// поэтому просто задаём нужные width/height — это быстрее, чем повёрнутые линии.
void SfmlRenderer::drawLine(sf::RenderTarget& target, sf::Vector2f a, sf::Vector2f b,
                            sf::Color color, float thickness) {
    sf::RectangleShape rect;

    if (a.x == b.x) {
        // Вертикальная стена
        rect.setSize(sf::Vector2f(thickness, b.y - a.y));
        rect.setPosition(a.x - thickness / 2.f, a.y);
    } else {
        // Горизонтальная стена
        rect.setSize(sf::Vector2f(b.x - a.x, thickness));
        rect.setPosition(a.x, a.y - thickness / 2.f);
    }

    rect.setFillColor(color);
    rect.setOutlineThickness(0);
    target.draw(rect);
}

void SfmlRenderer::draw(sf::RenderWindow& window, const maze_core::Maze& maze,
                        const pathfinding::Path& path,
                        std::optional<maze_core::Pos> start,
                        std::optional<maze_core::Pos> goal) {
    window.clear(sf::Color::Black);

    // Рисуем все стены лабиринта
    for (std::size_t r = 0; r < maze.getRows(); ++r) {
        for (std::size_t c = 0; c < maze.getCols(); ++c) {
            maze_core::Pos p(r, c);
            float x = marginPx_ + c * cellPx_;
            float y = marginPx_ + r * cellPx_;

            // Правая, нижняя, верхняя, левая стены клетки
            if (maze.hasWall(p, 0, 1))
                drawLine(window, {x + cellPx_, y}, {x + cellPx_, y + cellPx_}, sf::Color::White, 2.f);
            if (maze.hasWall(p, 1, 0))
                drawLine(window, {x, y + cellPx_}, {x + cellPx_, y + cellPx_}, sf::Color::White, 2.f);
            if (maze.hasWall(p, -1, 0))
                drawLine(window, {x, y}, {x + cellPx_, y}, sf::Color::White, 2.f);
            if (maze.hasWall(p, 0, -1))
                drawLine(window, {x, y}, {x, y + cellPx_}, sf::Color::White, 2.f);
        }
    }

    // Рисуем путь красной ломаной по центрам клеток
    for (std::size_t i = 0; i + 1 < path.size(); ++i) {
        drawLine(window, center(path[i]), center(path[i + 1]), sf::Color(220, 30, 30), 4.f);
    }

    // Точка старта — красная
    if (start) {
        sf::CircleShape dot(cellPx_ / 5.f);
        dot.setFillColor(sf::Color(255, 40, 40));
        dot.setPosition(center(*start) - sf::Vector2f(cellPx_ / 5.f, cellPx_ / 5.f));
        window.draw(dot);
    }

    // Точка финиша — синяя
    if (goal) {
        sf::CircleShape dot(cellPx_ / 5.f);
        dot.setFillColor(sf::Color(60, 60, 255));
        dot.setPosition(center(*goal) - sf::Vector2f(cellPx_ / 5.f, cellPx_ / 5.f));
        window.draw(dot);
    }

    window.display();
}

std::optional<maze_core::Pos> SfmlRenderer::toCell(const maze_core::Maze& maze,
                                                    sf::Vector2i mouse) const {
    long r = (mouse.y - static_cast<int>(marginPx_)) / static_cast<int>(cellPx_);
    long c = (mouse.x - static_cast<int>(marginPx_)) / static_cast<int>(cellPx_);

    if (r < 0 || c < 0 || static_cast<std::size_t>(r) >= maze.getRows() ||
        static_cast<std::size_t>(c) >= maze.getCols()) {
        return std::nullopt;
    }

    return maze_core::Pos(static_cast<std::size_t>(r), static_cast<std::size_t>(c));
}

} // namespace rendering