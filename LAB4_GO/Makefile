GO ?= go
TARGET := multithreading_lab_app
SOURCES := $(wildcard *.go common/*.go synchronization/*.go maternity_statistics/*.go bankers_algorithm/*.go)

.PHONY: all run clean

all: $(TARGET)

$(TARGET): Makefile go.mod $(SOURCES)
	$(GO) build -buildvcs=false -o $@ .

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)
