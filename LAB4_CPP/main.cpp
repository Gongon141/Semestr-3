#include "synchronization/primitives.h"
#include "maternity_statistics/statistics.h"
#include "bankers_algorithm/bankers.h"

#include <iostream>

int main() {
    while (true) {
        // Главное меню программы
        std::cout << "\n=== Лабораторная работа №4. Многопоточность ===\n"
                  << "  1. Примитивы синхронизации\n"
                  << "  2. Роддом (вариант 16)\n"
                  << "  3. Алгоритм банкира (вариант 1)\n"
                  << "  0. Выход\n"
                  << "Выбор: ";
                  
        int choice = 0;
        // Если введен неверный символ или EOF, выходим из программы
        if (!(std::cin >> choice)) return 0;

        switch (choice) {
            case 1: synchronization::runSynchronizationBenchmark(); break;
            case 2: maternity_statistics::runMaternityStatistics(); break;
            case 3: bankers_algorithm::runBankersAlgorithm();       break;
            case 0: return 0;
            default: std::cout << "Неверный пункт.\n";
        }
    }
}