ROOT := $(abspath .)
BUILD := $(ROOT)/../build/native
COMPAT_BUILD := $(ROOT)/../build/compat
PYTHON ?= python3
CC = clang
LD = ld.lld

.PHONY: all kernel initramfs compositor shell iso test security-test services-test clean
all: kernel initramfs

kernel:
	$(MAKE) -C kernel CC=$(CC) LD=$(LD)
	mkdir -p $(BUILD)
	cp kernel/build/kernel.elf $(BUILD)/kernel.elf

initramfs:
	mkdir -p $(BUILD)
	$(PYTHON) initramfs/mkinitramfs.py --root initramfs/root --output $(BUILD)/initramfs.cpio

compositor:
	if [ -d desktop/compositor/build/meson-private ]; then \
		meson setup --reconfigure desktop/compositor/build desktop/compositor; \
	else \
		meson setup desktop/compositor/build desktop/compositor; \
	fi
	meson compile -C desktop/compositor/build

shell:
	if [ -d desktop/shell/build/meson-private ]; then \
		meson setup --reconfigure desktop/shell/build desktop/shell; \
	else \
		meson setup desktop/shell/build desktop/shell; \
	fi
	meson compile -C desktop/shell/build

iso:
	bash scripts/build-iso.sh

test: security-test services-test
	$(PYTHON) -m unittest discover -s tests -v

services-test:
	PYTHONPATH=$(ROOT)/services $(PYTHON) -m unittest discover -s services/tests -v

security-test:
	mkdir -p $(BUILD)
	$(CC) -std=c11 -Wall -Wextra -Werror -I../foundation ../foundation/security.c tests/test_security_foundation.c -o $(BUILD)/security-test
	$(BUILD)/security-test

resource-governor-test:
	mkdir -p $(BUILD)
	$(CC) -std=c11 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror -I../foundation ../foundation/resource_governor.c ../tests/test_resource_governor.c -o $(BUILD)/resource-governor-tests
	$(BUILD)/resource-governor-tests

clean:
	$(MAKE) -C kernel clean
	rm -rf $(BUILD) $(COMPAT_BUILD) desktop/compositor/build desktop/shell/build
