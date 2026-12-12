#ifndef RENDERER_H
#define RENDERER_H

#include <cstdint>
#include <optional>
#include <SFML/Graphics.hpp>
#include "../maze_core/maze.h"
#include "../pathfinding/pathfinder.h"

namespace rendering {

// Абстрактный рисовальщик лабиринта.
// Приложение работает с интерфейсом, а не с конкретной библиотекой —
// это полиморфизм: можно заменить SFML на другую библиотеку, не трогая приложение.
class Renderer {
public:
    virtual ~Renderer() = default;

    // Отрисовать лабиринт, путь и точки старта/финиша в окно
    virtual void draw(sf::RenderWindow& window,
                      const maze_core::Maze& maze,
                      const pathfinding::Path& path,
                      std::optional<maze_core::Pos> start,
                      std::optional<maze_core::Pos> goal) = 0;

    // Перевести координаты мыши в позицию клетки (nullopt, если кликнули мимо поля)
    virtual std::optional<maze_core::Pos> toCell(const maze_core::Maze& maze,
                                                 sf::Vector2i mouse) const = 0;
};

// Реализация на SFML: чёрный фон, белые стены, красный путь,
// красная точка старта, синяя точка финиша.
class SfmlRenderer : public Renderer {
public:
    // cellPx — размер клетки в пикселях, marginPx — отступ от края окна
    SfmlRenderer(std::uint32_t cellPx, std::uint32_t marginPx);

    void draw(sf::RenderWindow& window,
              const maze_core::Maze& maze,
              const pathfinding::Path& path,
              std::optional<maze_core::Pos> start,
              std::optional<maze_core::Pos> goal) override;

    std::optional<maze_core::Pos> toCell(const maze_core::Maze& maze,
                                         sf::Vector2i mouse) const override;

    std::uint32_t getCellPx() const { return cellPx_; }
    std::uint32_t getMarginPx() const { return marginPx_; }

private:
    std::uint32_t cellPx_;
    std::uint32_t marginPx_;

    // Центр клетки в пиксельных координатах
    sf::Vector2f center(maze_core::Pos p) const;

    // Нарисовать отрезок стены (горизонтальный или вертикальный) заданной толщины
    static void drawLine(sf::RenderTarget& target, sf::Vector2f a, sf::Vector2f b,
                         sf::Color color, float thickness);
};

} // namespace rendering

#endif