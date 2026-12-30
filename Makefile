PYTHON ?= python3
NPM ?= npm
CMAKE ?= cmake
BUILD_DIR ?= build/duck-os
BUILD_TYPE ?= Release
JOBS ?= 2

.PHONY: help duck-os duck-os-check check test configure build-native test-native test-kernel test-python test-browser duck-os-image build-image clean

help:
	@printf '%s\n' \
	  'Duck OS — canonical monolithic product entry points:' \
	  '  make duck-os        Run the full available host checks, then build the Stage 1 OS image' \
	  '  make duck-os-check  Run native, kernel-contract, Python and Mora shell checks' \
	  '  make duck-os-image  Build the canonical x86_64 BIOS/UEFI Stage 1 image' \
	  '  make build-native   Build the root CMake-owned native contracts and libraries' \
	  '  make test-kernel    Build and run the kernel/foundation C contract tests' \
	  '  make clean          Remove the canonical build directory'

# Run sequentially so two CMake invocations never mutate the same build tree.
duck-os:
	$(MAKE) duck-os-check
	$(MAKE) duck-os-image

duck-os-check:
	$(MAKE) test-native
	$(MAKE) test-python
	$(MAKE) test-browser

check: duck-os-check

test: duck-os-check

configure:
	$(CMAKE) -S . -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=$(BUILD_TYPE) -DBUILD_TESTING=ON -DDAK_BUILD_NATIVE_MORA=OFF

build-native: configure
	$(CMAKE) --build $(BUILD_DIR) --parallel $(JOBS)

test-native: build-native
	ctest --test-dir $(BUILD_DIR) --output-on-failure

# The root kernel/foundation contracts are the only kernel tests in the
# canonical product graph. native/kernel remains a separately documented
# bring-up track and is not built as a second OS image by this entry point.
test-kernel: configure
	$(CMAKE) --build $(BUILD_DIR) --target dakos_boot_info_tests dakos_frame_allocator_tests dakos_idt_tests dakos_gdt_tests dak_capability_ledger_tests --parallel $(JOBS)
	ctest --test-dir $(BUILD_DIR) -R '^(dakos-boot-info-contract|dakos-frame-allocator|dakos-idt-contract|dakos-x86-64-gdt-tss|dak-capability-ledger)$$' --output-on-failure

test-python:
	$(PYTHON) -m pip install -e . --no-deps
	dak-lco --help
	dak-digital-necropolis --help
	$(PYTHON) -m unittest discover -s tests -v
	$(PYTHON) tools/validate_app_catalog.py
	$(PYTHON) tools/validate_duck_subsystem_matrix.py
	$(PYTHON) tools/validate_system_apps.py
	$(PYTHON) tools/validate_engineering_evolution.py
	$(PYTHON) tools/validate_duck_platform.py

test-browser:
	$(NPM) test

duck-os-image: configure
	$(CMAKE) --build $(BUILD_DIR) --target duck-os-image --parallel $(JOBS)

# Transitional alias for existing scripts.
build-image: duck-os-image

clean:
	$(CMAKE) -E rm -rf $(BUILD_DIR)
