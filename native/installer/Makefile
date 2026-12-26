PYTHON ?= python3
CC ?= cc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
BUILD_DIR ?= ../../build/duck-installer-storage-tests

.PHONY: test test-python test-c clean

test: test-python test-c

test-python:
	$(PYTHON) -m unittest discover -s . -p 'test_*.py' -v

test-c: | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I../storage/include ../storage/src/duck_block_device.c ../storage/tests/test_block_device.c -o $(BUILD_DIR)/test-block-device
	$(BUILD_DIR)/test-block-device
	$(CC) $(CFLAGS) -I../vfs/include ../vfs/src/duck_vfs.c ../vfs/tests/test_vfs.c -o $(BUILD_DIR)/test-vfs
	$(BUILD_DIR)/test-vfs

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

clean:
	rm -rf $(BUILD_DIR)
