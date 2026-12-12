GO ?= go
# Проект собирается и в распакованной папке без метаданных Git.
export GOFLAGS += -buildvcs=false
BENCHTIME ?= 100ms
PREPARED_BENCHTIME ?= 256x
COVERAGE_HTML = report/coverage.html

.PHONY: all run test lint coverage benchmark clean

all:
	$(GO) build -o lab3 .

run: all
	./lab3

test:
	$(GO) test -count=1 ./...

lint:
	$(GO) vet ./...
	$(GO) run honnef.co/go/tools/cmd/staticcheck@v0.5.1 ./...
	@test -z "$$(gofmt -l *.go console/*.go structures/*.go)" || { echo "Проверь форматирование командой gofmt -w *.go structures/*.go"; exit 1; }

coverage:
	@mkdir -p report
	@$(GO) test -count=1 -coverprofile=report/coverage.out ./...
	@$(GO) tool cover -html=report/coverage.out -o "$(COVERAGE_HTML)"
	@$(GO) tool cover -func=report/coverage.out > report/coverage.txt
	@awk '/^total:/ { print; if ($$3 + 0 < 85) exit 1 }' report/coverage.txt
	@echo "HTML-отчёт: $(COVERAGE_HTML)"
	@if [ -n "$$DISPLAY$$WAYLAND_DISPLAY" ] && command -v xdg-open >/dev/null 2>&1; then \
		xdg-open "$(COVERAGE_HTML)" >/dev/null 2>&1 & \
	fi

benchmark:
	@mkdir -p report
	# Замеры без отдельной подготовки каждого объекта.
	$(GO) test -run='^$$' -bench='^Benchmark(ArrayGet|ListFind|PushPop|TreeFind|HashFind|ArrayRead|ListRead|StackQueueRead|TreeRead|HashConstructors|HashRead)$$' -benchmem -count=3 -benchtime=$(BENCHTIME) ./structures > report/benchmark.txt
	# Для остальных замеров на каждый вызов нужен новый образец.
	$(GO) test -run='^$$' -bench='^BenchmarkPrepared' -benchmem -count=3 -benchtime=$(PREPARED_BENCHTIME) ./structures >> report/benchmark.txt
	@cat report/benchmark.txt

clean:
	rm -f lab3
