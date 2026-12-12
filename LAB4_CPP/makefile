# Компилятор и флаги: C++20, оптимизация, потоки
CXX      := g++
CXXFLAGS := -std=c++20 -O2 -Wall -Wextra -pthread -I.
LDFLAGS  := -pthread

# Имя итогового исполняемого файла и папка для объектных файлов
TARGET := multithreading_lab_app
BUILD  := build

# Автоматический поиск всех .cpp файлов во всех папках
SRCS := $(wildcard *.cpp) \
        $(wildcard synchronization/*.cpp) \
        $(wildcard maternity_statistics/*.cpp) \
        $(wildcard bankers_algorithm/*.cpp)

# Преобразование путей .cpp в пути .o
OBJS := $(patsubst %.cpp,$(BUILD)/%.o,$(SRCS))

.PHONY: all clean run

all: $(TARGET)

# Линковка всех объектных файлов в один исполняемый
$(TARGET): $(OBJS)
	$(CXX) $(OBJS) -o $@ $(LDFLAGS)
	@echo "Готово: ./$(TARGET)"

# Компиляция каждого .cpp в .o с сохранением структуры папок
$(BUILD)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Запуск программы
run: $(TARGET)
	./$(TARGET)

# Очистка проекта
clean:
	rm -rf $(BUILD) $(TARGET)