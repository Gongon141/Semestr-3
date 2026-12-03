SOURCES = main.go $(wildcard structures/*.go tasks/*.go)

lab2: go.mod Makefile $(SOURCES)
	go build -buildvcs=false -o lab2 .

# Отдельная программа для сравнения цепочек и кукушки.
hash_check: go.mod Makefile $(wildcard structures/*.go cmd/hash_check/*.go)
	go build -buildvcs=false -o hash_check ./cmd/hash_check
