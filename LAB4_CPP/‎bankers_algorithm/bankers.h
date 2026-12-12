#pragma once

#include <vector>

namespace bankers_algorithm {

// Класс для реализации алгоритма банкира
class ResourceScheduler {
public:
    // Ввод матриц Allocation, Max и вектора Available
    void input();

    // Проверка системы на безопасное состояние (возвращает true, если безопасно)
    bool isSafe(std::vector<int>* safeSequence = nullptr) const;
    
    // Обработка запроса ресурсов от процесса
    bool requestResources(int pid, const std::vector<int>& req);
    
    // Вывод текущего состояния системы
    void printStatus() const;

    // Геттер для получения количества ресурсов (нужен для ввода запроса)
    int resourceCount() const { return m_; }

private:
    int n_{}; // Количество процессов
    int m_{}; // Количество типов ресурсов
    
    // Матрицы и вектор
    std::vector<std::vector<int>> alloc_, max_, need_;
    std::vector<int> avail_;
};

// Точка входа для меню
void runBankersAlgorithm();

} // namespace bankers_algorithm