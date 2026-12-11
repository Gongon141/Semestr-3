CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic
CPPFLAGS += -Istructures -Istorage -Iconsole
COVFLAGS = -std=c++17 -O0 -g --coverage -fprofile-abs-path
CPPCHECK ?= cppcheck
GCOVR ?= gcovr
COVERAGE_HTML = report/coverage/index.html
COVERAGE_LOG = build/coverage/demo.txt
COVERAGE_TEST_LOG = build/coverage/tests.txt

# Если версия Cppcheck поддерживает эту настройку, проверяем все ветви.
LINTFLAGS ?= $(shell $(CPPCHECK) --help 2>/dev/null | grep -q -- '--check-level=' && echo --check-level=exhaustive)

SOURCES = $(wildcard structures/*.cpp storage/*.cpp console/*.cpp)
HEADERS = $(wildcard structures/*.h storage/*.h console/*.h)
OBJECTS = $(patsubst %.cpp,build/%.o,$(SOURCES))
COVERAGE_OBJECTS = $(patsubst %.cpp,build/coverage/%.o,$(SOURCES))

TEST_SOURCES = $(wildcard tests/*.cpp)
TEST_HEADERS = $(wildcard tests/*.h)

.PHONY: all run test coverage lint benchmark clean

all: lab3

run: lab3
	./lab3

lab3: main.cpp $(OBJECTS) $(HEADERS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) main.cpp $(OBJECTS) $(LDFLAGS) -o $@

build/%.o: %.cpp $(HEADERS)
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

build/unit_tests: $(TEST_SOURCES) $(TEST_HEADERS) $(OBJECTS) $(HEADERS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(TEST_SOURCES) $(OBJECTS) $(LDFLAGS) -o $@

test: build/unit_tests
	./build/unit_tests

build/coverage/%.o: %.cpp $(HEADERS)
	@mkdir -p $(@D)
	@$(CXX) $(CPPFLAGS) $(COVFLAGS) -c $< -o $@

build/coverage/unit_tests: $(TEST_SOURCES) $(TEST_HEADERS) $(COVERAGE_OBJECTS) $(HEADERS)
	@$(CXX) $(CPPFLAGS) $(COVFLAGS) $(TEST_SOURCES) $(COVERAGE_OBJECTS) $(LDFLAGS) -o $@

build/coverage/lab3: main.cpp $(COVERAGE_OBJECTS) $(HEADERS)
	@$(CXX) $(CPPFLAGS) $(COVFLAGS) main.cpp $(COVERAGE_OBJECTS) $(LDFLAGS) -o $@

coverage: build/coverage/unit_tests build/coverage/lab3
	@find build/coverage -name '*.gcda' -delete
	@./build/coverage/unit_tests > "$(COVERAGE_TEST_LOG)" 2>&1 || { cat "$(COVERAGE_TEST_LOG)"; exit 1; }
	@tail -n 2 "$(COVERAGE_TEST_LOG)"
	@./build/coverage/lab3 --demo > "$(COVERAGE_LOG)"
	@./build/coverage/lab3 build/coverage/sample >> "$(COVERAGE_LOG)"
	@! ./build/coverage/lab3 arg1 arg2 >> "$(COVERAGE_LOG)" 2>&1
	@! ./build/coverage/lab3 "$(COVERAGE_LOG)" >> "$(COVERAGE_LOG)" 2>&1
	@./build/coverage/lab3 --help >> "$(COVERAGE_LOG)"
	@printf '9\n5\npush A\npush B\npop\nexit\n' | ./build/coverage/lab3 >> "$(COVERAGE_LOG)"
	@printf '0\n' | ./build/coverage/lab3 >> "$(COVERAGE_LOG)"
	@./build/coverage/lab3 < /dev/null >> "$(COVERAGE_LOG)"
	@! ./build/coverage/lab3 --interactive unknown >> "$(COVERAGE_LOG)" 2>&1
	@printf 'push A\nsave text build/coverage/stack.txt\npop\nload text build/coverage/stack.txt\npeek\nsave binary build/coverage/stack.bin\nload binary build/coverage/stack.bin\nexit\n' | ./build/coverage/lab3 --interactive stack >> "$(COVERAGE_LOG)"
	@mkdir -p report/coverage
	@$(GCOVR) --root . --filter '^(structures|storage|console)/' --filter '^main\.cpp$$' --html-details "$(COVERAGE_HTML)" --txt report/coverage/summary.txt --print-summary --fail-under-line 85 build/coverage
	@echo "HTML-отчёт: $(COVERAGE_HTML)"
	@if [ -n "$$DISPLAY$$WAYLAND_DISPLAY" ] && command -v xdg-open >/dev/null 2>&1; then \
		xdg-open "$(COVERAGE_HTML)" >/dev/null 2>&1 & \
	fi

lint:
	$(CPPCHECK) --std=c++17 --enable=warning,style,performance,portability --error-exitcode=1 --inline-suppr --quiet $(LINTFLAGS) $(CPPFLAGS) structures storage console main.cpp benchmarks tests

build/benchmarks: benchmarks/Benchmarks.cpp $(OBJECTS) $(HEADERS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< $(OBJECTS) $(LDFLAGS) -o $@

benchmark: build/benchmarks
	@mkdir -p report
	./build/benchmarks > report/benchmark.txt
	@cat report/benchmark.txt

clean:
	rm -rf build lab3
