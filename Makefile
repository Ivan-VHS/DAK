PYTHON ?= python3
NPM ?= npm
CMAKE ?= cmake
BUILD_DIR ?= build/monolithic-native
BUILD_TYPE ?= Release
JOBS ?= 2

.PHONY: help check test configure build-native audit-production test-native test-kernel test-python test-browser build-image clean

help:
	@printf '%s\n' \
	  'DAK unified build and test entry points:' \
	  '  make check         Run the audit and test native, kernel, Python and browser layers' \
	  '  make audit-production Run the read-only production readiness audit' \
	  '  make build-native  Configure and build the root CMake native contracts' \
	  '  make test-kernel   Build the freestanding kernel/initramfs and run native kernel tests' \
	  '  make test-python   Run Python tests and repository contract validators' \
	  '  make test-browser  Run the Mora browser-shell tests' \
	  '  make build-image   Build the native kernel and initramfs without running every test'

check: audit-production test-native test-kernel test-python test-browser

audit-production:
	$(PYTHON) tools/production_audit.py --profile development --format text

test: check

configure:
	$(CMAKE) -S . -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=$(BUILD_TYPE) -DBUILD_TESTING=ON -DDAK_BUILD_NATIVE_MORA=OFF

build-native: configure
	$(CMAKE) --build $(BUILD_DIR) --parallel $(JOBS)

test-native: build-native
	ctest --test-dir $(BUILD_DIR) --output-on-failure

test-kernel:
	$(MAKE) -C native kernel initramfs security-test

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

build-image:
	$(MAKE) -C native kernel initramfs

clean:
	$(CMAKE) -E rm -rf $(BUILD_DIR)
