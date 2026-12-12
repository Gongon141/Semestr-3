#pragma once

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

// Структура для хранения статистики одного теста (как в BenchmarkDotNet)
struct BenchmarkStats {
    double minMs = 0.0;
    double maxMs = 0.0;
    double meanMs = 0.0;
    double medianMs = 0.0;
    double stddevMs = 0.0;
    int    measuredRuns = 0;
};

// Шаблонная функция для прогона тестов и сбора статистики
template <typename Func>
BenchmarkStats measure(Func func, int warmupRuns = 1, int measuredRuns = 5) {
    // Прогревочные прогоны: нужны, чтобы кэш процессора и ОС "привыкли" к задаче
    for (int i = 0; i < warmupRuns; ++i) func();

    std::vector<double> times;
    times.reserve(measuredRuns);
    
    // Основные замеры
    for (int i = 0; i < measuredRuns; ++i) {
        auto start = std::chrono::steady_clock::now();
        func();
        auto end = std::chrono::steady_clock::now();
        times.push_back(std::chrono::duration<double, std::milli>(end - start).count());
    }
    
    // Сортировка для поиска медианы и минимума/максимума
    std::sort(times.begin(), times.end());

    // Вычисление среднего значения
    double sum = 0.0;
    for (double t : times) sum += t;
    double mean = sum / times.size();

    // Вычисление стандартного отклонения (квадратный корень из дисперсии)
    double sqSum = 0.0;
    for (double t : times) sqSum += (t - mean) * (t - mean);

    return {
        times.front(), // min
        times.back(),  // max
        mean,          // mean
        times[times.size() / 2], // median
        std::sqrt(sqSum / times.size()), // stddev
        measuredRuns
    };
}

// Печать заголовка таблицы
inline void printBenchmarkHeader(const std::string& title) {
    std::cout << "\n=== Benchmark: " << title << " ===\n"
              << std::left
              << std::setw(32) << "Case"
              << std::setw(12) << "Min(ms)"
              << std::setw(12) << "Mean(ms)"
              << std::setw(12) << "Median(ms)"
              << std::setw(12) << "StdDev"
              << "\n";
}

// Печать одной строки результатов
inline void printBenchmarkRow(const std::string& name, const BenchmarkStats& s) {
    std::cout << std::left << std::fixed << std::setprecision(3)
              << std::setw(32) << name
              << std::setw(12) << s.minMs
              << std::setw(12) << s.meanMs
              << std::setw(12) << s.medianMs
              << std::setw(12) << s.stddevMs
              << "\n";
}