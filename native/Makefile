ROOT := $(abspath .)
BUILD := $(ROOT)/../build/native
COMPAT_BUILD := $(ROOT)/../build/compat
PYTHON ?= python3
CC = clang
LD = ld.lld

.PHONY: all kernel initramfs compositor shell iso test security-test clean cloud-core cloud-core-test
all: kernel initramfs

# First-party Reaper-governed cloud service host (C11 + SQLite).
CLOUD_SOURCE := $(ROOT)/services/ivhs_cloud
CLOUD_BUILD := $(ROOT)/../build/ivhs-cloud-core

cloud-core:
	cmake -S $(CLOUD_SOURCE) -B $(CLOUD_BUILD) -DCMAKE_BUILD_TYPE=Release
	cmake --build $(CLOUD_BUILD) --parallel

cloud-core-test: cloud-core
	ctest --test-dir $(CLOUD_BUILD) --output-on-failure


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

test: security-test
	$(PYTHON) -m unittest discover -s tests -v

security-test:
	mkdir -p $(BUILD)
	clang -std=c11 -Wall -Wextra -Werror -I../foundation ../foundation/security.c tests/test_security_foundation.c -o $(BUILD)/security-test
	$(BUILD)/security-test

clean:
	$(MAKE) -C kernel clean
	rm -rf $(BUILD) $(COMPAT_BUILD) desktop/compositor/build desktop/shell/build
