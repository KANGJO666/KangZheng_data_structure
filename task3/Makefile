CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -Werror -O2
CPPFLAGS = -Iinclude
ifeq ($(OS),Windows_NT)
EXE = .exe
endif

LIB_SRC = src/generator.c src/block_io.c src/internal_sort.c src/min_heap.c \
          src/loser_tree.c src/verify.c src/external_sort.c
HEADERS = $(wildcard include/*.h)
TESTS = test_generator test_internal_sort test_merge_structures test_external_sort

.PHONY: all test
all: build/extsort$(EXE) $(addprefix build/,$(addsuffix $(EXE),$(TESTS)))

build:
ifeq ($(OS),Windows_NT)
	if not exist build mkdir build
else
	mkdir -p build
endif

build/extsort$(EXE): $(LIB_SRC) src/main.c $(HEADERS) | build
	$(CC) $(CFLAGS) $(CPPFLAGS) $(LIB_SRC) src/main.c -o $@

build/test_%$(EXE): tests/test_%.c $(LIB_SRC) $(HEADERS) | build
	$(CC) $(CFLAGS) $(CPPFLAGS) $(LIB_SRC) $< -o $@

test: all
	./build/test_generator$(EXE)
	./build/test_internal_sort$(EXE)
	./build/test_merge_structures$(EXE)
	./build/test_external_sort$(EXE)
