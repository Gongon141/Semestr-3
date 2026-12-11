#include "TestRunner.h"

#include <iostream>
#include <string_view>

using namespace std;

void runStructureTests(TestRunner& test);
void runSerializationTests(TestRunner& test);
void runConsoleTests(TestRunner& test);

// Сигнатура основной функции соответствует C++17.
// cppcheck-suppress constParameter
int main(int argc, char* argv[]) {
    string_view filter;
    bool listOnly = false;
    if (argc == 2) {
        string_view option = argv[1];
        if (option == "--list-tests") {
            listOnly = true;
        } else if (option.rfind("--filter=", 0) == 0 && option.size() > 9) {
            filter = option.substr(9);
        } else {
            cerr << "Запуск: ./build/unit_tests [--list-tests | --filter=имя]\n";
            return 2;
        }
    } else if (argc > 2) {
        cerr << "Запуск: ./build/unit_tests [--list-tests | --filter=имя]\n";
        return 2;
    }

    TestRunner test(cout, filter, listOnly);
    runStructureTests(test);
    runSerializationTests(test);
    runConsoleTests(test);
    return test.finish();
}
