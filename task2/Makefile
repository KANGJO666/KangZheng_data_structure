CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -Werror -O2
CPPFLAGS = -Iinclude
ifeq ($(OS),Windows_NT)
EXE = .exe
endif

.PHONY: all test
all: build/formatter$(EXE) build/test_formatter$(EXE)

build:
ifeq ($(OS),Windows_NT)
	if not exist build mkdir build
else
	mkdir -p build
endif

build/formatter$(EXE): src/formatter.c src/main.c include/formatter.h | build
	$(CC) $(CFLAGS) $(CPPFLAGS) src/formatter.c src/main.c -o $@

build/test_formatter$(EXE): src/formatter.c tests/test_formatter.c include/formatter.h | build
	$(CC) $(CFLAGS) $(CPPFLAGS) src/formatter.c tests/test_formatter.c -o $@

test: all
	./build/test_formatter$(EXE)
