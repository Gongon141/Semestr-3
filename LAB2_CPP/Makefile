CXXFLAGS = -std=c++17 -O2

SOURCES = main.cpp $(wildcard structures/*.cpp tasks/*.cpp)
HEADERS = $(wildcard structures/*.h tasks/*.h)

# Собираем программу заново после изменения исходников или заголовков.
lab2: $(SOURCES) $(HEADERS) Makefile
	$(CXX) $(CXXFLAGS) $(SOURCES) -o lab2

# Отдельная программа для эмпирического сравнения из задания 6.1.
hash_check: tests/HashComparison.cpp structures/CuckooHash.cpp structures/CuckooHash.h structures/HashKey.h structures/HashTable.h structures/SinglyList.h
	$(CXX) $(CXXFLAGS) tests/HashComparison.cpp structures/CuckooHash.cpp -o hash_check
