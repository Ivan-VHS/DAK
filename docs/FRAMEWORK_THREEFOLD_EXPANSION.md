# Three-layer desktop framework expansion

`dak.frameworks` turns Mora's existing toolkit policy into a deterministic opt-in planner: it resolves optional toolkit dependencies, enforces one primary widget toolkit, rejects web-shell frameworks, applies a package budget, and keeps GPU/FFI/platform adapters in separate processes. It describes integrations only; it does not import or install packages.

Run `PYTHONPATH=. python -m unittest tests.test_framework_scale3 -v` from the repository root.
