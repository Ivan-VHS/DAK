PYTHON ?= python3
NPM ?= npm
CMAKE ?= cmake
BUILD_DIR ?= build/monolithic-native
BUILD_TYPE ?= Release
JOBS ?= 2

.PHONY: help check test configure build-native test-native test-kernel test-python test-browser build-image clean

help:
	@printf '%s\\n' \\
	  'DAK unified build and test entry points:' \\
	  '  make check         Build and test native contracts, kernel, Python and browser shell' \\
	  '  make build-native  Configure and build the root CMake native contracts' \\
	  '  make test-kernel   Build the freestanding kernel/initramfs and run native kernel tests' \\
	  '  make test-python   Run Python tests and repository contract validators' \\
	  '  make test-browser  Run the Mora browser-shell tests' \\
	  '  make build-image   Build the native kernel and initramfs without running every test'

check: test-native test-kernel test-python test-browser

test: check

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
	$(PYTHON) scripts/validate_portfolio_task.py --expected-repository Ivan-VHS/DAK
	$(PYTHON) tools/validate_app_catalog.py
	$(PYTHON) tools/validate_system_apps.py
	$(PYTHON) tools/validate_engineering_evolution.py

test-browser:
	$(NPM) test

build-image:
	$(MAKE) -C native kernel initramfs

clean:
	$(CMAKE) -E rm -rf $(BUILD_DIR)
