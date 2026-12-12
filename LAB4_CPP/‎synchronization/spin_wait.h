#pragma once

#include <chrono>
#include <thread>

// Собственная реализация System.Threading.SpinWait (C#)
// Смысл: сначала крутимся в цикле (busy-spin), потом отдаем поток ОС (yield), потом спим.
class SpinWait {
public:
    // Один "шаг" ожидания (аналог SpinOnce)
    void spinOnce() {
        if (count_ < kBusySpins) {
            // Активное ожидание (ничего не делаем, но грузим CPU). Эффективно для очень коротких секций.
        } else if (count_ < kBusySpins + kYieldSpins) {
            // Отдаем управление ОС (поток переходит в состояние Ready, но не спит)
            std::this_thread::yield();
        } else {
            // Если ждем слишком долго, переходим в сон на 1 микросекунду, чтобы не жечь CPU
            std::this_thread::sleep_for(std::chrono::microseconds(1));
        }
        ++count_; // Увеличиваем счетчик попыток
    }

    // Ждать до тех пор, пока предикат не вернет true
    template <typename Predicate>
    void spinUntil(Predicate pred) {
        while (!pred()) spinOnce();
    }

    // Сброс состояния (нужно, если используем объект повторно)
    void reset() { count_ = 0; }

private:
    static constexpr int kBusySpins  = 10; // Количество "холостых" оборотов
    static constexpr int kYieldSpins = 20; // Количество отдач управления
    int count_ = 0;
};