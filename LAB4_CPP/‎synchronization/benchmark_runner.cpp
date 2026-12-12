#include "synchronization/primitives.h"
#include "common/benchmark.h"

#include <barrier>
#include <iomanip>
#include <iostream>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

namespace synchronization {

namespace {
// Вспомогательная функция: запускает N потоков с заданной операцией
int runAllThreads(CounterOperation op, int numThreads, int iterations) {
    int counter = 0;
    std::vector<std::thread> threads;
    threads.reserve(numThreads);
    
    // Создаем потоки, передавая им ссылку на счетчик и число итераций
    for (int i = 0; i < numThreads; ++i)
        threads.emplace_back(op, std::ref(counter), iterations);
        
    // Ожидаем завершения всех потоков
    for (auto& t : threads) t.join();
    return counter;
}
} // namespace

void runSynchronizationBenchmark() {
    int numThreads = 0;
    int numIterations = 0;
    int measuredRuns = 0;

    std::cout << "\n--- Задание 1: гонка и примитивы синхронизации ---\n";
    std::cout << "Введите количество потоков: ";
    std::cin >> numThreads;
    std::cout << "Введите количество итераций на поток: ";
    std::cin >> numIterations;
    std::cout << "Введите количество замеров для статистики: ";
    std::cin >> measuredRuns;

    // Валидация ввода
    if (numThreads <= 0 || numIterations <= 0 || measuredRuns <= 0) {
        std::cout << "Ошибка: значения должны быть больше нуля.\n";
        return;
    }

    std::cout << "\nЗапуск теста (Потоков: " << numThreads 
              << ", Итераций: " << numIterations 
              << ", Замеров: " << measuredRuns << ")...\n";

    // Барьер для одновременного старта потоков (чтобы честно замерить время)
    std::mutex barrier_mutex;
    auto sync_ptr = std::make_shared<std::barrier<>>(numThreads);
    
    // Лямбда-функция для барьера (так как std::barrier требует синхронизации)
    auto barrier_op = [sync_ptr, &barrier_mutex](int& counter, int iters) {
        sync_ptr->arrive_and_wait(); // Ждем всех
        for (int i = 0; i < iters; ++i) {
            std::lock_guard<std::mutex> lock(barrier_mutex);
            ++counter;
        }
    };

    // Список всех тестируемых примитивов
    std::vector<Primitive> primitives = {
        {"Без синхронизации", incrementWithoutSync},
        {"Mutex",             incrementWithMutex},
        {"Semaphore",         incrementWithSemaphore},
        {"Barrier+Mutex",     barrier_op},
        {"SpinLock",          incrementWithSpinlock},
        {"SpinWait",          incrementWithSpinWait},
        {"Monitor",           incrementWithMonitor},
    };

    printBenchmarkHeader("Примитивы синхронизации");
    
    // Прогоняем каждый примитив через бенчмарк
    for (const auto& p : primitives) {
        auto stats = measure([&] { runAllThreads(p.operation, numThreads, numIterations); }, 1, measuredRuns);
        printBenchmarkRow(p.name, stats);
    }

    // Проверка корректности (итоговый счетчик должен быть равен потоки * итерации)
    std::cout << "\nПроверка корректности (ожидаемое counter = "
              << static_cast<long long>(numThreads) * numIterations << "):\n";
    for (const auto& p : primitives) {
        int counter = runAllThreads(p.operation, numThreads, numIterations);
        std::cout << "  " << std::left << std::setw(24) << p.name
                  << " counter = " << counter << "\n";
    }
}

} // namespace synchronization