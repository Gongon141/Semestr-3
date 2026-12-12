#include "maternity_statistics/statistics.h"
#include "common/stopwatch.h"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <thread>
#include <vector>

namespace maternity_statistics {

// Вычисление возраста матери на момент родов
int motherAgeAtBirth(const MaternityRecord& r) {
    int age = r.childBirth.year - r.motherBirth.year;
    // Если день/месяц рождения ребенка меньше, значит год еще не "наступил"
    if (r.childBirth.month < r.motherBirth.month ||
        (r.childBirth.month == r.motherBirth.month && r.childBirth.day < r.motherBirth.day))
        --age;
    return age;
}

// Генерация случайных записей (сид фиксирован, чтобы результаты были воспроизводимы)
std::vector<MaternityRecord> generateRecords(int count) {
    std::vector<MaternityRecord> data(count);
    std::mt19937 rng(42); // Генератор псевдослучайных чисел
    std::uniform_int_distribution<int> yearDist(1950, 2005);
    std::uniform_int_distribution<int> monthDist(1, 12);
    std::uniform_int_distribution<int> dayDist(1, 28);
    std::uniform_int_distribution<int> childYearDist(2010, 2025);
    
    for (int i = 0; i < count; ++i) {
        data[i].fio         = "Women_" + std::to_string(i);
        data[i].motherBirth = {dayDist(rng), monthDist(rng), yearDist(rng)};
        data[i].childBirth  = {dayDist(rng), monthDist(rng), childYearDist(rng)};
    }
    return data;
}

// Однопоточный подсчет
ProcessingResult processSingle(const std::vector<MaternityRecord>& data,
                               const Date& from, const Date& to) {
    long long sum = 0;
    int       count = 0;
    for (const auto& r : data) {
        int cd = r.childBirth.toDays();
        // Проверяем, попадает ли дата родов в диапазон
        if (cd >= from.toDays() && cd <= to.toDays()) {
            sum += motherAgeAtBirth(r);
            ++count;
        }
    }
    // Защита от деления на ноль
    return {count ? static_cast<double>(sum) / count : 0.0, count};
}

// Многопоточный подсчет
ProcessingResult processMulti(const std::vector<MaternityRecord>& data,
                              const Date& from, const Date& to, int threadsCount) {
    // Локальные суммы для каждого потока (чтобы избежать гонки данных)
    std::vector<long long> localSum(threadsCount, 0);
    std::vector<int>       localCount(threadsCount, 0);
    std::vector<std::thread> threads;

    // Вычисляем размер блока для каждого потока
    std::size_t chunk = (data.size() + threadsCount - 1) / threadsCount;
    
    for (int t = 0; t < threadsCount; ++t) {
        threads.emplace_back([&, t] {
            std::size_t begin = t * chunk;
            std::size_t end   = std::min(begin + chunk, data.size());
            long long s = 0;
            int       c = 0;
            // Поток обрабатывает только свой кусок массива
            for (std::size_t i = begin; i < end; ++i) {
                int cd = data[i].childBirth.toDays();
                if (cd >= from.toDays() && cd <= to.toDays()) {
                    s += motherAgeAtBirth(data[i]);
                    ++c;
                }
            }
            localSum[t]   = s;
            localCount[t] = c;
        });
    }
    
    for (auto& th : threads) th.join(); // Ждем все потоки

    // Собираем результаты (редукция)
    long long totalSum   = std::accumulate(localSum.begin(), localSum.end(), 0LL);
    int       totalCount = std::accumulate(localCount.begin(), localCount.end(), 0);
    return {totalCount ? static_cast<double>(totalSum) / totalCount : 0.0, totalCount};
}

// Меню задания 2
void runMaternityStatistics() {
    int N = 0;
    int numThreads = 0;

    std::cout << "\n--- Задание 2: роддом (вариант 16) ---\n";
    std::cout << "Введите размер массива данных (количество записей): ";
    std::cin >> N;
    std::cout << "Введите количество потоков для многопоточной версии: ";
    std::cin >> numThreads;

    if (N <= 0 || numThreads <= 0) {
        std::cout << "Ошибка: значения должны быть больше нуля.\n";
        return;
    }

    const Date from{1, 1, 2020};
    const Date to  {31, 12, 2022};

    std::cout << "\nГенерация " << N << " записей...\n";
    auto data = generateRecords(N);

    Stopwatch sw;

    // Замер однопоточной версии
    sw.start();
    auto r1 = processSingle(data, from, to);
    sw.stop();
    double t1 = sw.elapsedMilliseconds();

    // Замер многопоточной версии
    sw.restart();
    auto r2 = processMulti(data, from, to, numThreads);
    sw.stop();
    double t2 = sw.elapsedMilliseconds();

    std::cout << "\nРезультаты (Записей: " << N << ", Потоков: " << numThreads << "):\n"
              << std::fixed << std::setprecision(2)
              << "Однопоточно : avg = " << r1.averageAge
              << " лет, найдено = " << r1.found
              << ", время = " << t1 << " мс\n"
              << "Многопоточно: avg = " << r2.averageAge
              << " лет, найдено = " << r2.found
              << ", время = " << t2 << " мс\n"
              << "Ускорение   : " << (t2 > 0 ? t1 / t2 : 0.0) << "x\n";
}

} // namespace maternity_statistics