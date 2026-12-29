PYTHON ?= python3
CARGO ?= cargo

.PHONY: check test python-check rust-check

# Verify both supported desktop surfaces in one repository-owned entry point.
check: python-check rust-check

test: check

python-check:
	$(PYTHON) -m compileall -q oplague_app.py oplage_app.py tests
	$(PYTHON) -m unittest discover -s tests -v
	$(PYTHON) -m oplague --verify
	$(PYTHON) -m oplague --catalog

rust-check:
	$(CARGO) fmt --all -- --check
	$(CARGO) test --workspace
	$(CARGO) clippy --workspace --all-targets -- -D warnings
	$(CARGO) build -p oplague-desktop
