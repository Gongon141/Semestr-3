#pragma once

#include <iosfwd>
#include <string_view>

class TestRunner {
public:
    using TestFunction = void (*)(TestRunner&);

    TestRunner(std::ostream& output, std::string_view filter, bool listOnly);
    void run(std::string_view name, TestFunction function);
    void check(bool passed, const char* expression, const char* file, int line, bool stop);
    int finish() const;

private:
    std::ostream& output;
    std::string_view filter;
    bool listOnly;
    int tests = 0;
    int failedTests = 0;
    int checks = 0;
    int failedChecks = 0;
};

// Макросы передают в раннер условие, имя файла и номер строки.
#define EXPECT(condition) test.check(static_cast<bool>(condition), #condition, __FILE__, __LINE__, false)
#define ASSERT(condition) test.check(static_cast<bool>(condition), #condition, __FILE__, __LINE__, true)
