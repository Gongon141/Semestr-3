#pragma once

#include <condition_variable>
#include <mutex>

// Собственная реализация System.Threading.Monitor (C#)
// В C++ это достигается комбинацией мьютекса и условной переменной.
class Monitor {
public:
    // Захват блокировки (вход в критическую секцию)
    void enter() { mutex_.lock(); }
    
    // Освобождение блокировки (выход из критической секции)
    void exit()  { mutex_.unlock(); }

    // Ожидание сигнала (временно отпускает мьютекс, чтобы другие могли войти)
    void wait(std::unique_lock<std::mutex>& lock) { cv_.wait(lock); }

    // Разбудить один ожидающий поток
    void pulse()    { cv_.notify_one(); }
    
    // Разбудить все ожидающие потоки
    void pulseAll() { cv_.notify_all(); }

    // Возврат ссылки на мьютекс для использования в std::unique_lock
    std::mutex& mutex() { return mutex_; }

private:
    std::mutex              mutex_; // Защита критической секции
    std::condition_variable cv_;    // Ожидание сигнала
};