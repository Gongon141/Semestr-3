#include "pathfinder.h"
#include <algorithm>
#include <queue>
#include <stack>

namespace pathfinding {

// Вспомогательная функция: восстановить путь из массива родителей.
// parent[i] хранит индекс клетки-родителя для клетки i.
// Идём от goal к start, потом разворачиваем.
static Path buildPath(const std::vector<long>& parent, std::size_t goalId, std::size_t cols) {
    Path res;
    long cur = static_cast<long>(goalId);

    while (cur != parent[cur]) {
        res.emplace_back(
            static_cast<std::size_t>(cur) / cols,
            static_cast<std::size_t>(cur) % cols
        );
        cur = parent[cur];
    }

    // Добавляем стартовую клетку
    res.emplace_back(
        static_cast<std::size_t>(cur) / cols,
        static_cast<std::size_t>(cur) % cols
    );

    std::reverse(res.begin(), res.end());
    return res;
}

std::optional<Path> BfsFinder::find(const maze_core::Maze& maze,
                                    maze_core::Pos start,
                                    maze_core::Pos goal) const {
    if (!maze.inside(start) || !maze.inside(goal)) return std::nullopt;

    std::size_t cols = maze.getCols();
    std::size_t total = maze.getRows() * cols;

    // parent[i] = индекс клетки-родителя для клетки i.
    // -1 означает "ещё не посещена".
    std::vector<long> parent(total, -1);

    std::queue<maze_core::Pos> q;
    q.push(start);
    parent[start.row * cols + start.col] = static_cast<long>(start.row * cols + start.col);

    // Обход в ширину: пока не нашли goal или не обошли всё
    while (!q.empty()) {
        maze_core::Pos cur = q.front();
        q.pop();

        if (cur.row == goal.row && cur.col == goal.col) break;

        for (maze_core::Pos nb : maze.neighbors(cur)) {
            long id = static_cast<long>(nb.row * cols + nb.col);
            if (parent[id] == -1) {
                parent[id] = static_cast<long>(cur.row * cols + cur.col);
                q.push(nb);
            }
        }
    }

    long goalId = static_cast<long>(goal.row * cols + goal.col);
    if (parent[goalId] == -1) return std::nullopt; // путь не найден

    return buildPath(parent, static_cast<std::size_t>(goalId), cols);
}

std::optional<Path> DfsFinder::find(const maze_core::Maze& maze,
                                    maze_core::Pos start,
                                    maze_core::Pos goal) const {
    if (!maze.inside(start) || !maze.inside(goal)) return std::nullopt;

    std::size_t cols = maze.getCols();
    std::size_t total = maze.getRows() * cols;
    std::vector<long> parent(total, -1);

    std::stack<maze_core::Pos> st;
    st.push(start);
    parent[start.row * cols + start.col] = static_cast<long>(start.row * cols + start.col);

    // Обход в глубину: берём последнюю добавленную клетку
    while (!st.empty()) {
        maze_core::Pos cur = st.top();
        st.pop();

        if (cur.row == goal.row && cur.col == goal.col) break;

        for (maze_core::Pos nb : maze.neighbors(cur)) {
            long id = static_cast<long>(nb.row * cols + nb.col);
            if (parent[id] == -1) {
                parent[id] = static_cast<long>(cur.row * cols + cur.col);
                st.push(nb);
            }
        }
    }

    long goalId = static_cast<long>(goal.row * cols + goal.col);
    if (parent[goalId] == -1) return std::nullopt;

    return buildPath(parent, static_cast<std::size_t>(goalId), cols);
}

std::unique_ptr<PathFinder> FinderFactory::create(const std::string& name) {
    if (name == "bfs") return std::make_unique<BfsFinder>();
    if (name == "dfs") return std::make_unique<DfsFinder>();
    return nullptr;
}

} // namespace pathfinding