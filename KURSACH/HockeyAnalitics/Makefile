CXX ?= g++
PKG_CONFIG ?= pkg-config
PACKAGES := Qt6Widgets Qt6Network sqlite3
SOURCES := src/main.cpp src/store.cpp src/crypto.cpp src/legacy_crypto.cpp
HEADERS := src/store.h src/crypto.h
COMPILE_FLAGS = $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -O2 -Wall -Wextra -fPIC $(shell $(PKG_CONFIG) --cflags $(PACKAGES))

HockeyAnalytics: $(SOURCES) $(HEADERS) Makefile
	$(CXX) $(COMPILE_FLAGS) $(SOURCES) $(LDFLAGS) $(shell $(PKG_CONFIG) --libs $(PACKAGES)) -o $@

.PHONY: clean
clean:
	$(RM) HockeyAnalytics
