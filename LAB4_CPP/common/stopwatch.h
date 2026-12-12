#pragma once

#include <chrono>

// Аналог C# System.Diagnostics.Stopwatch для точного замера времени
class Stopwatch {
public:
    // Запуск таймера
    void start() {
        start_ = clock::now();
        running_ = true;
    }
    
    // Остановка таймера и накопление времени
    void stop() {
        if (running_) {
            elapsed_ += clock::now() - start_;
            running_ = false;
        }
    }
    
    // Сброс накопленного времени
    void reset() {
        elapsed_ = clock::duration::zero();
        running_ = false;
    }
    
    // Перезапуск (сброс + старт)
    void restart() {
        reset();
        start();
    }
    
    // Получение прошедшего времени в миллисекундах
    double elapsedMilliseconds() const {
        auto total = elapsed_;
        if (running_) total += clock::now() - start_;
        return std::chrono::duration<double, std::milli>(total).count();
    }
    
    bool isRunning() const { return running_; }

private:
    // Используем steady_clock, так как он монотонный (не зависит от смены системного времени)
    using clock = std::chrono::steady_clock;
    clock::time_point start_{};      // Точка старта
    clock::duration   elapsed_{};    // Накопленное время
    bool              running_ = false; // Флаг работы
};