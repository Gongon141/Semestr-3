#pragma once

#include <functional>
#include <string>

namespace synchronization {

// Тип функции, которая инкрементирует счетчик заданное число раз
using CounterOperation = std::function<void(int&, int)>;

// Объявления функций синхронизации 
// Каждая принимает ссылку на общий счетчик и количество итераций
void incrementWithoutSync(int& counter, int iterations);
void incrementWithMutex(int& counter, int iterations);
void incrementWithSemaphore(int& counter, int iterations);
void incrementWithSpinlock(int& counter, int iterations);
void incrementWithSpinWait(int& counter, int iterations);
void incrementWithMonitor(int& counter, int iterations);

// Структура для хранения названия примитива и указателя на функцию
struct Primitive {
    std::string      name;
    CounterOperation operation;
};

// Точка входа для тестирования
void runSynchronizationBenchmark();

} // namespace synchronization