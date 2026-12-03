#pragma once

#include <iosfwd>
#include <string>

using namespace std;

// Точки входа заданий. main выбирает одну из них по аргументам запуска.
void runPostfix(istream& input, ostream& output);
void runSet(istream& input, ostream& output);
void runIntersection(istream& input, ostream& output);
void runPyramid(istream& input, ostream& output);
void runTree(istream& input, ostream& output);
void runRoutes(istream& input, ostream& output);
void runCache(istream& input, ostream& output, ostream* liveOutput = nullptr);
