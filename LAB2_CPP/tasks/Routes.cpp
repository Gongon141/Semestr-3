#include "../structures/HashTable.h"
#include "../structures/Stack.h"
#include "../structures/SinglyList.h"
#include "Tasks.h"

#include <cstdint>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>

using namespace std;

namespace {

struct Server {
    string name;
    // У каждого сервера таблица исходящих маршрутов. Ключ — имя соседа,
    // значение — задержка прямого перехода к нему.
    ChainedHash<uint64_t> delays{4};

    // Эти поля заполняет заново каждый поиск пути.
    uint64_t distance = 0;
    Server* previous = nullptr;
    bool reached = false; // До сервера найден хотя бы один путь.
    bool visited = false; // Минимальная задержка уже известна окончательно.
};

class Network {
private:
    ChainedHash<Server> byName;      // Хранит серверы и находит их по имени.
    SinglyList<Server*> servers;    // Позволяет обойти их в порядке добавления.

    Server& getOrCreate(const string& name) {
        Server& server = byName.getOrCreate(name);
        if (server.name.empty()) {
            // Имя из команды всегда непустое. Пустое поле означает новую запись.
            server.name = name;
            servers.pushBack(&server);
        }
        return server;
    }

    Server* closest() {
        Server* best = nullptr;
        for (auto* node = servers.firstNode(); node != nullptr; node = node->next) {
            Server* item = node->value;
            if (!item->reached || item->visited) {
                continue;
            }
            if (best == nullptr || item->distance < best->distance) {
                best = item;
            }
        }
        return best;
    }

    void resetSearch() {
        for (auto* node = servers.firstNode(); node != nullptr; node = node->next) {
            Server* item = node->value;
            item->distance = 0;
            item->previous = nullptr;
            item->reached = false;
            item->visited = false;
        }
    }

    // Шаг Дейкстры. Проверяем, к каким серверам выгоднее идти через current.
    void updateNeighbors(Server* current) {
        for (auto* node = servers.firstNode(); node != nullptr; node = node->next) {
            Server* next = node->value;
            const uint64_t* delay = current->delays.get(next->name);
            if (delay == nullptr || next->visited) {
                continue;
            }

            // Сумма должна помещаться в тип задержки.
            if (*delay > numeric_limits<uint64_t>::max() - current->distance) {
                continue;
            }
            uint64_t candidate = current->distance + *delay;
            if (!next->reached || candidate < next->distance) {
                next->distance = candidate;
                next->reached = true;
                next->previous = current;
            }
        }
    }

    void printPath(const Server* finish, ostream& output) const {
        // Путь по предкам идёт от конца к началу. Стек меняет порядок.
        Stack path;
        for (const Server* item = finish; item != nullptr; item = item->previous) {
            path.push(item->name);
        }
        string name;
        path.pop(name);
        output << finish->distance << '\n' << name;
        while (path.pop(name)) {
            output << " -> " << name;
        }
        output << '\n';
    }

public:
    void setRoute(const string& from, const string& to, uint64_t delay) {
        Server& source = getOrCreate(from);
        getOrCreate(to);
        source.delays.set(to, delay);
    }

    void shortestPath(const string& from, const string& to, ostream& output) {
        Server* source = byName.get(from);
        Server* finish = byName.get(to);
        if (source == nullptr || finish == nullptr) {
            output << "Маршрут не найден\n";
            return;
        }
        resetSearch();
        source->reached = true;
        while (true) {
            Server* current = closest();
            if (current == nullptr) {
                output << "Маршрут не найден\n";
                return;
            }
            // До ближайшего сервера уже нельзя добраться быстрее через другой сервер.
            if (current == finish) {
                printPath(finish, output);
                return;
            }
            current->visited = true;
            updateNeighbors(current);
        }
    }
};

uint64_t readDelay(istream& input) {
    string token;
    uint64_t delay;
    if (!(input >> token)) {
        throw runtime_error("укажи задержку маршрута");
    }
    istringstream number(token);
    number >> delay;
    if (token[0] < '0' || token[0] > '9' || number.fail() || !number.eof()) {
        throw runtime_error("задержка должна быть целым неотрицательным числом");
    }
    return delay;
}

} // namespace

void runRoutes(istream& input, ostream& output) {
    Network network;
    string command;
    string from;
    string to;
    while (input >> command) {
        if (!(input >> from >> to)) {
            throw runtime_error("ожидались два имени сервера");
        }
        if (command == "SET") {
            uint64_t delay = readDelay(input);
            network.setRoute(from, to, delay);
        } else if (command == "GET") {
            network.shortestPath(from, to, output);
        } else {
            throw runtime_error("неизвестная команда " + command);
        }
    }
}
