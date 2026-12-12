# Компилятор и стандарт C++
CXX = g++
CXXFLAGS = -std=c++20 -Wall -Wextra -I.

# SFML ищем через pkg-config (пакет libsfml-dev)
SFML = $(shell pkg-config --cflags --libs sfml-graphics sfml-window sfml-system)

# Ядро проекта без графики — переиспользуется и в приложении, и в тесте
CORE = maze_core/maze.cpp maze_core/generator.cpp pathfinding/pathfinder.cpp

# Целевые файлы
BIN = bin/maze_app
CHECK = bin/check_maze

# Цель по умолчанию — собрать приложение
all: $(BIN)

# Основное приложение: main + app + renderer + ядро
$(BIN): main.cpp app/app.cpp rendering/renderer.cpp $(CORE)
	mkdir -p bin
	$(CXX) $(CXXFLAGS) main.cpp app/app.cpp rendering/renderer.cpp $(CORE) -o $(BIN) $(SFML) -lpthread

# Консольная проверка идеальности лабиринта
$(CHECK): tools/check_maze.cpp $(CORE)
	mkdir -p bin
	$(CXX) $(CXXFLAGS) tools/check_maze.cpp $(CORE) -o $(CHECK)

# Запустить тесты идеальности
check: $(CHECK)
	./$(CHECK)

# Запустить приложение
run: all
	./$(BIN)

# Очистить собранные файлы
clean:
	rm -rf bin