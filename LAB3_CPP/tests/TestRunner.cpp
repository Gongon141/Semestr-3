#include "TestRunner.h"

#include <exception>
#include <ostream>

using namespace std;

namespace {

// Сигнал завершить текущий тест и перейти к следующему.
struct StopTest {};

}

TestRunner::TestRunner(ostream& output, string_view filter, bool listOnly)
    : output(output), filter(filter), listOnly(listOnly) {}

void TestRunner::run(string_view name, TestFunction function) {
    if (name.find(filter) == string_view::npos) {
        return;
    }
    tests++;
    if (listOnly) {
        output << name << '\n';
        return;
    }

    output << "[ RUN      ] " << name << '\n';
    int failuresBefore = failedChecks;
    try {
        function(*this);
    } catch (const StopTest&) {
        // Неудачная проверка уже записана в check.
    } catch (const exception& error) {
        failedChecks++;
        output << "Исключение: " << error.what() << '\n';
    } catch (...) {
        failedChecks++;
        output << "Неизвестное исключение\n";
    }

    if (failedChecks == failuresBefore) {
        output << "[       OK ] " << name << '\n';
    } else {
        failedTests++;
        output << "[  FAILED  ] " << name << '\n';
    }
}

void TestRunner::check(bool passed, const char* expression, const char* file, int line, bool stop) {
    checks++;
    if (passed) {
        return;
    }

    failedChecks++;
    output << file << ':' << line << ": не выполнено условие " << expression << '\n';
    if (stop) {
        throw StopTest{};
    }
}

int TestRunner::finish() const {
    if (tests == 0) {
        output << "Тесты по этому имени не найдены\n";
        return 1;
    }
    if (!listOnly) {
        output << "[==========] Тестов: " << tests << ", проверок: " << checks << '\n';
        output << "[  PASSED  ] " << tests - failedTests << '\n';
        if (failedTests != 0) {
            output << "[  FAILED  ] " << failedTests << '\n';
        }
    }
    return failedTests == 0 ? 0 : 1;
}
