#include "bankers_algorithm/bankers.h"

#include <iostream>

namespace bankers_algorithm {

// Ввод исходных данных
void ResourceScheduler::input() {
    std::cout << "Количество процессов: ";
    std::cin >> n_;
    std::cout << "Количество типов ресурсов: ";
    std::cin >> m_;

    alloc_.assign(n_, std::vector<int>(m_));
    max_.assign(n_, std::vector<int>(m_));
    need_.assign(n_, std::vector<int>(m_));
    avail_.assign(m_, 0);

    std::cout << "Матрица Allocation (" << n_ << " x " << m_ << "):\n";
    for (int i = 0; i < n_; ++i)
        for (int j = 0; j < m_; ++j) std::cin >> alloc_[i][j];

    std::cout << "Матрица Max:\n";
    for (int i = 0; i < n_; ++i)
        for (int j = 0; j < m_; ++j) std::cin >> max_[i][j];

    std::cout << "Вектор Available (" << m_ << "): ";
    for (int j = 0; j < m_; ++j) std::cin >> avail_[j];

    // Вычисляем матрицу Need = Max - Allocation
    for (int i = 0; i < n_; ++i)
        for (int j = 0; j < m_; ++j)
            need_[i][j] = max_[i][j] - alloc_[i][j];
}

// Алгоритм проверки безопасности (поиск безопасной последовательности)
bool ResourceScheduler::isSafe(std::vector<int>* safeSequence) const {
    std::vector<int>  work   = avail_;         // Копия доступных ресурсов
    std::vector<bool> finish(n_, false);       // Флаги завершения процессов
    std::vector<int>  order;                   // Безопасная последовательность

    int count = 0;
    // Пытаемся найти процессы, которые могут завершиться
    while (count < n_) {
        bool progress = false;
        for (int i = 0; i < n_; ++i) {
            if (finish[i]) continue; // Процесс уже завершен
            
            // Проверяем, хватает ли ресурсов для завершения процесса i
            bool ok = true;
            for (int j = 0; j < m_; ++j)
                if (need_[i][j] > work[j]) { ok = false; break; }
                
            if (!ok) continue; // Не хватает
            
            // Если хватает, "завершаем" его и возвращаем ресурсы
            for (int j = 0; j < m_; ++j) work[j] += alloc_[i][j];
            finish[i] = true;
            order.push_back(i);
            ++count;
            progress = true;
        }
        // Если за полный проход не завершился ни один процесс, значит тупик
        if (!progress) break;
    }
    
    if (safeSequence) *safeSequence = order;
    return count == n_; // Если завершились все - система безопасна
}

// Обработка запроса ресурсов
bool ResourceScheduler::requestResources(int pid, const std::vector<int>& req) {
    // 1. Проверка: запрос не должен превышать Need
    for (int j = 0; j < m_; ++j)
        if (req[j] > need_[pid][j]) { std::cout << "Ошибка: запрос > Need\n"; return false; }
        
    // 2. Проверка: запрос не должен превышать Available
    for (int j = 0; j < m_; ++j)
        if (req[j] > avail_[j])    { std::cout << "P" << pid << " ждёт ресурсов\n"; return false; }

    // 3. Пробное выделение ресурсов
    for (int j = 0; j < m_; ++j) {
        avail_[j]      -= req[j];
        alloc_[pid][j] += req[j];
        need_[pid][j]  -= req[j];
    }
    
    // 4. Проверка безопасности после выделения
    if (isSafe()) {
        std::cout << "Запрос P" << pid << " удовлетворён.\n";
        return true;
    }
    
    // Если небезопасно - откатываем изменения
    for (int j = 0; j < m_; ++j) {
        avail_[j]      += req[j];
        alloc_[pid][j] -= req[j];
        need_[pid][j]  += req[j];
    }
    std::cout << "Запрос P" << pid << " отклонён (небезопасно).\n";
    return false;
}

// Вывод статуса системы
void ResourceScheduler::printStatus() const {
    std::vector<int> seq;
    if (isSafe(&seq)) {
        std::cout << "Система БЕЗОПАСНА. Последовательность: ";
        for (std::size_t i = 0; i < seq.size(); ++i) {
            std::cout << "P" << seq[i];
            if (i + 1 < seq.size()) std::cout << " -> ";
        }
        std::cout << "\n";
    } else {
        std::cout << "Система НЕБЕЗОПАСНА (возможен deadlock).\n";
    }
}

// Меню задания 3
void runBankersAlgorithm() {
    std::cout << "\n--- Задание 3: алгоритм банкира (вариант 1) ---\n";
    ResourceScheduler s;
    s.input();
    s.printStatus();

    std::cout << "\nНомер процесса для запроса (-1 — выход): ";
    int pid = -1;
    std::cin >> pid;
    if (pid < 0) return;

    int m = s.resourceCount();
    std::vector<int> req(m);
    std::cout << "Введите " << m << " чисел: ";
    for (int j = 0; j < m; ++j) std::cin >> req[j];

    s.requestResources(pid, req);
    s.printStatus();
}

} // namespace bankers_algorithm