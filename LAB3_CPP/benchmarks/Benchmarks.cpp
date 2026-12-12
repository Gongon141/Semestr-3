#include "Array.h"
#include "CuckooHash.h"
#include "DoublyList.h"
#include "FullBinaryTree.h"
#include "HashTable.h"
#include "Queue.h"
#include "SinglyList.h"
#include "Stack.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>

using namespace std;

namespace {

using Clock = chrono::steady_clock;

constexpr int fastRepeats = 100000;
constexpr int searchRepeats = 10000;
constexpr int batchSize = 32;
constexpr int batchCount = 8;

// Запись результата сохраняет вычисления внутри цикла замера.
volatile size_t resultSink = 0;

void printMedian(const string& name, int elements, int iterations, const double (&times)[3]) {
    array<double, 3> sorted{times[0], times[1], times[2]};
    sort(sorted.begin(), sorted.end());
    cout << name << '\t' << elements << '\t' << iterations << '\t'
         << fixed << setprecision(2) << sorted[1] << '\n';
}

// Для чтения можно много раз использовать один и тот же объект.
template <class Operation>
void measure(const string& name, int elements, int iterations, Operation operation) {
    double times[3];
    for (double& time : times) {
        auto start = Clock::now();
        for (int i = 0; i < iterations; i++) {
            resultSink = operation();
        }
          auto elapsed = Clock::now() - start;
        time = chrono::duration<double, nano>(elapsed).count() / iterations;
    }

    printMedian(name, elements, iterations, times);
}

// Каждая операция в партии получает свою структуру в одинаковом состоянии.
// Наполнение и освобождение образцов выполняются за пределами таймера.
template <class Sample, class Prepare, class Operation>
void measurePrepared(const string& name, int elements, Prepare prepare, Operation operation) {
    const int iterations = batchSize * batchCount;
    double times[3];
    for (double& time : times) {
        Clock::duration elapsed{};
        for (int batch = 0; batch < batchCount; batch++) {
            Sample samples[batchSize];
            for (Sample& sample : samples) {
                prepare(sample);
            }

            bool results[batchSize];
            auto start = Clock::now();
            for (int i = 0; i < batchSize; i++) {
                // Чтение адреса через volatile сохраняет работу с каждым образцом.
                Sample* volatile sample = &samples[i];
                results[i] = operation(*sample);
            }
            elapsed += Clock::now() - start;

            if (find(begin(results), end(results), false) != end(results)) {
                throw runtime_error("Не удалось выполнить операцию " + name);
            }
        }
        time = chrono::duration<double, nano>(elapsed).count() / iterations;
    }

    printMedian(name, elements, iterations, times);
}

template <class Container, class Fill>
void measureLifetime(const string& name, int elements, Fill fill) {
    // optional позволяет отдельно вызвать конструктор и деструктор.
    measurePrepared<optional<Container>>(name + ".Constructor", 0,
        [](auto&) {},
        [](auto& object) {
            object.emplace();
            return true;
        }
    );

    measurePrepared<optional<Container>>(name + ".Destructor", elements,
        [&](auto& object) {
            fill(object.emplace());
        },
        [](auto& object) {
            object.reset();
            return true;
        }
    );
}

template <class Print>
void measurePrint(const string& name, int elements, Print print) {
    measurePrepared<ostringstream>(name, elements,
        [](ostringstream&) {},
        [&](ostringstream& output) {
            print(output);
            return output.good();
        }
    );
}

template <class Container>
struct LoadSample {
    Container container;
    istringstream input;
};
template <class Container>
void measureSerialization(const string& name, int elements, const Container& container) {
    // Строковые потоки измеряют работу формата без обращения к диску.
    for (Format format : {Format::Text, Format::Binary}) {
        const string suffix = format == Format::Text ? ".Text" : ".Binary";
        ostringstream example;
        if (!container.save(example, format)) {
            throw runtime_error("Не удалось подготовить данные " + name + suffix);
        }
        const string data = example.str();

        measurePrepared<ostringstream>(name + ".Save" + suffix, elements,
            [](ostringstream&) {},
            [&](ostringstream& output) {
                return container.save(output, format);
            }
        );

        measurePrepared<LoadSample<Container>>(name + ".Load" + suffix, elements,
            [&](LoadSample<Container>& sample) {
                sample.input.str(data);
            },
            [&](LoadSample<Container>& sample) {
                return sample.container.load(sample.input, format);
            }
        );
    }
}

void fillArray(Array& array, int size) {
    for (int i = 0; i < size; i++) {
        array.pushBack("value");
    }
}

void benchmarkArray() {
    constexpr int size = 100;
    const auto fill = [](Array& array) {
        fillArray(array, size);
    };

    const string added = "new";
    measureLifetime<Array>("Array", size, fill);

    measurePrepared<Array>("Array.PushBack", size, fill, [&](Array& array) {
        return array.pushBack(added);
    });
    measurePrepared<Array>("Array.Insert", size, fill, [&](Array& array) {
        return array.insert(size / 2, added);
    });
    measurePrepared<Array>("Array.Remove", size, fill, [](Array& array) {
        return array.remove(size / 2);
    });
    measurePrepared<Array>("Array.Set", size, fill, [&](Array& array) {
        return array.set(size / 2, added);
    });
    for (int length : {100, 200}) {
        Array array;
        fillArray(array, length);
        const int index = length - 1;
        measure("Array.Get", length, fastRepeats, [&]() {
            return array.get(index).size();
        });
    }

    Array array;
    fill(array);
    measure("Array.GetSize", size, fastRepeats, [&]() {
        return array.getSize();
    });
    measurePrint("Array.Print", size, [&](ostream& output) {
        array.print(output);
    });
    measureSerialization("Array", size, array);
}

template <class List>
void fillList(List& list, int size) {
    list.pushBack("first");
    for (int i = 2; i < size; i++) {
        list.pushBack("value");
    }
    list.pushBack("last");
}

template <class List, class PrintForward, class PrintBackward>
void benchmarkList(const string& name, const string& forwardName, const string& backwardName,
                   PrintForward printForward, PrintBackward printBackward) {
    constexpr int size = 100;
    const auto fill = [](List& list) {
        fillList(list, size);
    };
    const string first = "first";
    const string last = "last";
    const string added = "new";

    measureLifetime<List>(name, size, fill);

    measurePrepared<List>(name + ".PushFront", size, fill, [&](List& list) {
        list.pushFront(added);
        return true;
    });
    measurePrepared<List>(name + ".PushBack", size, fill, [&](List& list) {
        list.pushBack(added);
        return true;
    });
    measurePrepared<List>(name + ".InsertBefore", size, fill, [&](List& list) {
        return list.insertBefore(last, added);
    });
    measurePrepared<List>(name + ".InsertAfter", size, fill, [&](List& list) {
        return list.insertAfter(last, added);
    });
    measurePrepared<List>(name + ".PopFront", size, fill, [](List& list) {
        return list.popFront();
    });
 measurePrepared<List>(name + ".PopBack", size, fill, [](List& list) {
        return list.popBack();
    });
    measurePrepared<List>(name + ".RemoveBefore", size, fill, [&](List& list) {
        return list.removeBefore(last);
    });
    measurePrepared<List>(name + ".RemoveAfter", size, fill, [&](List& list) {
        return list.removeAfter(first);
    });
    measurePrepared<List>(name + ".RemoveValue", size, fill, [&](List& list) {
        return list.removeValue(last);
    });

    for (int length : {100, 1000, 10000}) {
        List list;
        fillList(list, length);
        // Чтобы найти последнее значение, нужно пройти весь список.
        measure(name + ".Find", length, searchRepeats, [&]() {
            return list.contains(last);
        });
    }

    List list;
    fill(list);
    string value;
    measure(name + ".Get", size, searchRepeats, [&]() {
        return list.get(size - 1, value);
    });
    measurePrint(name + "." + forwardName, size, [&](ostream& output) {
        printForward(list, output);
    });
    measurePrint(name + "." + backwardName, size, [&](ostream& output) {
        printBackward(list, output);
    });
    measureSerialization(name, size, list);
}

template <class Container>
void benchmarkStackOrQueue(const string& name) {
    constexpr int size = 100;
    const auto fill = [](Container& container) {
        for (int i = 0; i < size; i++) {
            container.push("value");
        }
    };
    const string added = "new";
    string value;

    measureLifetime<Container>(name, size, fill);

    measurePrepared<Container>(name + ".Push", size, fill, [&](Container& container) {
        container.push(added);
        return true;
    });
    measurePrepared<Container>(name + ".Pop", size, fill, [&](Container& container) {
        return container.pop(value);
    });

    Container empty;
    measure(name + ".PushPop", 1, fastRepeats, [&]() {
        empty.push(added);
        return empty.pop(value);
    });

    Container container;
    fill(container);
    measure(name + ".Peek", size, fastRepeats, [&]() {
        return container.peek(value);
    });
     measurePrint(name + ".Print", size, [&](ostream& output) {
        container.print(output);
    });
    measureSerialization(name, size, container);
}

void fillTree(FullBinaryTree& tree, int size) {
    for (int i = 1; i <= size; i++) {
        tree.insert(to_string(i));
    }
}

void benchmarkTree() {
    constexpr int size = 31;
    const auto fill = [](FullBinaryTree& tree) {
        fillTree(tree, size);
    };
    const string last = to_string(size);
    const string left = "left";
    const string right = "right";
    const string added = "new";
    const string removed = "2";

    measureLifetime<FullBinaryTree>("FullBinaryTree", size, fill);

    measurePrepared<FullBinaryTree>("FullBinaryTree.Insert", size, fill,
        [&](FullBinaryTree& tree) {
            tree.insert(added);
            return true;
        }
    );
    measurePrepared<FullBinaryTree>("FullBinaryTree.AddChildren", size, fill,
        [&](FullBinaryTree& tree) {
            return tree.addChildren(last, left, right);
        }
    );
     measurePrepared<FullBinaryTree>("FullBinaryTree.Remove", size, fill,
        [&](FullBinaryTree& tree) {
            return tree.remove(removed);
        }
    );

    for (int length : {31, 255, 1023}) {
        FullBinaryTree tree;
        fillTree(tree, length);
        const string key = to_string(length);
        measure("FullBinaryTree.Find", length, searchRepeats, [&]() {
            return tree.contains(key);
        });
    }

    FullBinaryTree tree;
    fill(tree);
    measure("FullBinaryTree.IsFull", size, searchRepeats, [&]() {
        return tree.isFull();
    });
    measurePrint("FullBinaryTree.Print", size, [&](ostream& output) {
        tree.print(output);
    });
    measureSerialization("FullBinaryTree", size, tree);
}

template <class Table>
void fillHash(Table& table, int size) {
    for (int i = 0; i < size; i++) {
        table.set(to_string(i), i);
    }
}

template <class Table>
void benchmarkHash(const string& name) {
    constexpr int size = 100;
    const auto fill = [](Table& table) {
        fillHash(table, size);
    };
    const string added = "new";
    const string key = to_string(size / 2);

    measureLifetime<Table>(name, size, fill);

    measurePrepared<Table>(name + ".Set", size, fill, [&](Table& table) {
        table.set(added, -1);
        return true;
    });
    measurePrepared<Table>(name + ".Remove", size, fill, [&](Table& table) {
        return table.remove(key);
    });

    for (int length : {100, 1000, 10000}) {
        Table table;
        fillHash(table, length);
        const string lookup = to_string(length / 2);
        measure(name + ".Find", length, fastRepeats, [&]() {
            const int* value = table.get(lookup);
            if (value == nullptr) {
                return 0;
            }
            return *value;
        });
    }

    Table table;
    fill(table);
    table.get(key);
    // Читаем поля через адрес, чтобы замерить чтение на каждой итерации.
    Table* volatile measured = &table;
    measure(name + ".Size", size, fastRepeats, [&]() {
        return measured->size();
    });
    measure(name + ".Checks", size, fastRepeats, [&]() {
        return measured->checks();
    });
    measurePrepared<Table>(name + ".ResetChecks", size,
        [&](Table& sample) {
            fill(sample);
            sample.get(key);
        },
        [](Table& sample) {
            sample.resetChecks();
            return true;
        }
    );
    measureSerialization(name, size, table);
}

void benchmarkGetOrCreate() {
    constexpr int size = 100;
    const string added = "new";
    measurePrepared<ChainedHash<int>>("ChainedHash.GetOrCreate", size,
        [](ChainedHash<int>& table) {
            fillHash(table, size);
        },
        [&](ChainedHash<int>& table) {
            return table.getOrCreate(added) == 0;
        }
    );
}

void benchmarkRebuildCount() {
    constexpr int size = 100;
    CuckooHash table;
    fillHash(table, size);
    CuckooHash* volatile measured = &table;
    measure("CuckooHash.Rebuilds", size, fastRepeats, [&]() {
        return measured->rebuilds();
    });
}

}

int main() {
    cout << "Операция\tЭлементы\tПовторы\tМедиана, нс/операцию\n";

    try {
        benchmarkArray();
        benchmarkList<SinglyList>("SinglyList", "Print", "PrintReverse",
            [](const SinglyList& list, ostream& output) {
                list.print(output);
            },
            [](const SinglyList& list, ostream& output) {
                list.printReverse(output);
            }
        );
        benchmarkList<DoublyList>("DoublyList", "PrintForward", "PrintBackward",
            [](const DoublyList& list, ostream& output) {
                list.printForward(output);
            },
            [](const DoublyList& list, ostream& output) {
                list.printBackward(output);
            }
        );
        benchmarkStackOrQueue<Queue>("Queue");
        benchmarkStackOrQueue<Stack>("Stack");
        benchmarkTree();
        benchmarkHash<ChainedHash<int>>("ChainedHash");
        benchmarkGetOrCreate();
        benchmarkHash<CuckooHash>("CuckooHash");
        benchmarkRebuildCount();
    } catch (const exception& error) {
        cerr << error.what() << '\n';
        return 1;
    }
}
