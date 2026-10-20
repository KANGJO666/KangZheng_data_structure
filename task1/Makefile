CC ?= gcc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -O2
CPPFLAGS = -Iinclude
BUILD_DIR = build

.PHONY: all test clean

all: $(BUILD_DIR)/test_array_set $(BUILD_DIR)/test_linked_set

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/test_array_set: src/array_set.c tests/test_array_set.c tests/set_cases.h include/set.h include/array_set.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) src/array_set.c tests/test_array_set.c -o $@

$(BUILD_DIR)/test_linked_set: src/linked_set.c tests/test_linked_set.c tests/set_cases.h include/set.h include/linked_set.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) src/linked_set.c tests/test_linked_set.c -o $@

test: all
	./$(BUILD_DIR)/test_array_set
	./$(BUILD_DIR)/test_linked_set

clean:
	$(RM) -r $(BUILD_DIR)
