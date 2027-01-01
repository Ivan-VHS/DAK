# Test fixtures

This directory contains small, deterministic inputs used by native and integration tests.

> Fixture policy review: 2026-12-02 · Fixtures are test data, not shipped runtime assets or evidence that an unimplemented feature exists.

- Keep fixtures synthetic and free of personal or machine-specific data.
- Record the format and the invariant each fixture exercises.
- Prefer the smallest input that reproduces the behavior under test.
- Do not store generated build outputs, downloaded binaries or mutable test results here.
