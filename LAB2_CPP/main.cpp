#include "tasks/Tasks.h"

#include <iostream>
#include <stdexcept>
#include <unistd.h>

using namespace std;

namespace {

void runTask(const string& task) {
    if (task == "stack") {
        runPostfix(cin, cout);
    } else if (task == "set") {
        runSet(cin, cout);
    } else if (task == "sets") {
        runIntersection(cin, cout);
    } else if (task == "pyramid") {
        runPyramid(cin, cout);
    } else if (task == "tree") {
        runTree(cin, cout);
    } else if (task == "routes") {
        runRoutes(cin, cout);
    } else if (task == "cache") {
        // В терминале ответ GET виден сразу. Итоговая строка идёт в cout.
        ostream* liveOutput = nullptr;
        if (isatty(STDIN_FILENO) && isatty(STDERR_FILENO)) {
            liveOutput = &cerr;
        }
        runCache(cin, cout, liveOutput);
    } else {
        throw runtime_error("неизвестный режим " + task);
    }
}

} // namespace

int main(int argc, char* argv[]) {
    try {
        if (argc != 2) {
            throw runtime_error("укажи режим: stack, set, sets, pyramid, tree, routes или cache");
        }
        runTask(argv[1]);
    } catch (const exception& error) {
        cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
