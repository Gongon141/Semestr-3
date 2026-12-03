#include "Tasks.h"
#include "../structures/Stack.h"

#include <sstream>
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>

using namespace std;
using Number = int64_t;

namespace {

constexpr Number minNumber = numeric_limits<Number>::min();
constexpr Number maxNumber = numeric_limits<Number>::max();

bool readInteger(const string& token, Number& value) {
    istringstream text(token);
    text >> value;
    // Для числа всё слово должно быть прочитано, включая возможный знак.
    return !text.fail() && text.eof();
}

// Проверяем диапазон до операции, чтобы само вычисление было безопасным.
Number multiply(Number left, Number right) {
    if (left == 0 || right == 0) {
        return 0;
    }

    bool fits;
    if (left > 0 && right > 0) {
        fits = left <= maxNumber / right;
    } else if (left < 0 && right < 0) {
        fits = left >= maxNumber / right;
    } else if (left > 0) {
        fits = right >= minNumber / left;
    } else {
        fits = left >= minNumber / right;
    }

    if (!fits) {
        throw runtime_error("переполнение int64");
    }
    return left * right;
}

Number calculate(Number left, Number right, char operation) {
    if (operation == '*') {
        return multiply(left, right);
    }

    if (operation == '+') {
        bool tooLarge = right > 0 && left > maxNumber - right;
        bool tooSmall = right < 0 && left < minNumber - right;
        if (tooLarge || tooSmall) {
            throw runtime_error("переполнение int64");
        }
        return left + right;
    }
    if (operation == '-') {
        bool tooLarge = right < 0 && left > maxNumber + right;
        bool tooSmall = right > 0 && left < minNumber + right;
        if (tooLarge || tooSmall) {
            throw runtime_error("переполнение int64");
        }
        return left - right;
    }

    if (right == 0) {
        throw runtime_error("деление на ноль");
    }
    if (left == minNumber && right == -1) {
        throw runtime_error("переполнение int64");
    }
    return left / right;
}

void applyToken(Stack& stack, const string& token) {
    Number value;
    if (readInteger(token, value)) {
        stack.push(to_string(value));
        return;
    }
    if (token.size() != 1 || string("+-*/").find(token[0]) == string::npos) {
        throw runtime_error("неизвестный операнд или операция: " + token);
    }
    string right;
    string left;
    // Для «8 2 -» сначала снимаем 2, потом 8. Считаем именно 8 - 2.
    if (!stack.pop(right) || !stack.pop(left)) {
        throw runtime_error("недостаточно операндов для " + token);
    }
    Number result = calculate(stoll(left), stoll(right), token[0]);
    stack.push(to_string(result));
}

} // namespace

void runPostfix(istream& input, ostream& output) {
    // Одно выражение занимает одну строку. Enter завершает ввод.
    string line;
    if (!getline(input >> ws, line)) {
        throw runtime_error("выражение пустое");
    }

    istringstream expression(line);
    // Стек хранит числа. После каждой операции кладём её результат обратно.
    Stack stack;
    string first;
    string token;
    expression >> first;
    Number value;
    if (expression >> token) {
        applyToken(stack, first);
        do {
            applyToken(stack, token);
        } while (expression >> token);
    } else if (readInteger(first, value)) {
        stack.push(to_string(value));
    } else {
        // В компактной записи 314*+ каждая цифра — отдельное число.
        for (char symbol : first) {
            applyToken(stack, string(1, symbol));
        }
    }
    string result;
    string unused;
    if (!stack.pop(result) || stack.peek(unused)) {
        throw runtime_error("выражение должно оставить ровно одно число");
    }
    output << result << '\n';
}
