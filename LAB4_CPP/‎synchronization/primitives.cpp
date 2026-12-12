#include "synchronization/primitives.h"
#include "synchronization/spin_wait.h"
#include "synchronization/monitor.h"

#include <atomic>
#include <mutex>
#include <semaphore>

namespace synchronization {

namespace {
    // Глобальные примитивы (разделяются между потоками)
    std::mutex                 g_mutex;
    std::counting_semaphore<1> g_semaphore{1};
    std::atomic_flag           g_spin_flag  = ATOMIC_FLAG_INIT;
    std::atomic<bool>          g_spin_guard{false};
    Monitor                    g_monitor;
}

// Гонка данных: без синхронизации потоки перезаписывают результаты друг друга
void incrementWithoutSync(int& counter, int iterations) {
    for (int i = 0; i < iterations; ++i) {
        int temp = counter;          // Читаем
        std::this_thread::yield();   // Даем ОС переключить поток (для наглядности гонки)
        counter = temp + 1;          // Пишем (потеря обновлений неизбежна)
    }
}

// Использование мьютекса (аналог lock в C#)
void incrementWithMutex(int& counter, int iterations) {
    for (int i = 0; i < iterations; ++i) {
        std::lock_guard<std::mutex> lock(g_mutex); // Автоматический захват/освобождение
        ++counter; // Атомарная операция под защитой
    }
}

// Использование семафора (счетчик равен 1, работает как мьютекс)
void incrementWithSemaphore(int& counter, int iterations) {
    for (int i = 0; i < iterations; ++i) {
        g_semaphore.acquire(); // Уменьшаем счетчик (если 0 - ждем)
        ++counter;
        g_semaphore.release(); // Увеличиваем счетчик (будим следующего)
    }
}

// Использование самописного SpinLock (атомарный флаг)
void incrementWithSpinlock(int& counter, int iterations) {
    for (int i = 0; i < iterations; ++i) {
        // Крутимся, пока флаг не станет свободен, и захватываем его
        while (g_spin_flag.test_and_set(std::memory_order_acquire)) {}
        ++counter;
        // Освобождаем флаг
        g_spin_flag.clear(std::memory_order_release);
    }
}

// Использование самописного SpinWait (с backoff-стратегией)
void incrementWithSpinWait(int& counter, int iterations) {
    SpinWait sw; // Локальный объект для каждого потока
    for (int i = 0; i < iterations; ++i) {
        // Ждем, пока g_spin_guard не станет false, и сразу ставим true
        sw.spinUntil([] {
            return !g_spin_guard.exchange(true, std::memory_order_acquire);
        });
        sw.reset(); // Сбрасываем счетчики ожидания
        ++counter;
        g_spin_guard.store(false, std::memory_order_release);
    }
}

// Использование самописного Monitor
void incrementWithMonitor(int& counter, int iterations) {
    for (int i = 0; i < iterations; ++i) {
        g_monitor.enter(); // Вход в критическую секцию
        ++counter;
        g_monitor.exit();  // Выход
    }
}

} // namespace synchronization