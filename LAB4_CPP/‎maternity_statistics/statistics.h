#pragma once

#include <string>
#include <vector>

namespace maternity_statistics {

// Структура для хранения даты
struct Date {
    int day{};
    int month{};
    int year{};
    
    // Преобразование в условные дни для быстрого сравнения
    int toDays() const { return year * 365 + month * 30 + day; }
};

// Структура записи роддома
struct MaternityRecord {
    std::string fio;         // ФИО матери
    Date motherBirth;        // Дата рождения матери
    Date childBirth;         // Дата рождения ребенка
};

// Вычисление возраста матери на момент родов (в годах)
int motherAgeAtBirth(const MaternityRecord& record);

// Генерация случайных тестовых данных
std::vector<MaternityRecord> generateRecords(int count);

// Результат обработки
struct ProcessingResult {
    double averageAge{};     // Средний возраст
    int    found{};          // Количество найденных записей
};

// Однопоточная обработка
ProcessingResult processSingle(const std::vector<MaternityRecord>& data,
                               const Date& from, const Date& to);

// Многопоточная обработка
ProcessingResult processMulti(const std::vector<MaternityRecord>& data,
                              const Date& from, const Date& to,
                              int threadsCount);

// Точка входа для меню
void runMaternityStatistics();

} // namespace maternity_statistics