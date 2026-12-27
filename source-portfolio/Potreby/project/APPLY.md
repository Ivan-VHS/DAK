# Potreby release-quality patch

This change set is based on the public `main` snapshot observed at commit:

`bd158cff0e75101ae4c004e0f7a8fa1f6275970fbb429445d95f65b945641752`

Apply from the Potreby repository root:

```sh
git apply --check Potreby-release-quality.patch
git apply Potreby-release-quality.patch
```

The patch adds the release-preflight tool and tests, connects that test suite to CTest, expands CI to package and verify the actual TGZ, adds a Clang ASan/UBSan build, verifies release source identity before publishing, validates Reaper contracts on both the reference and VM engines, and adds release/cross-repository calibration documentation.

The release preflight is intentionally read-only: it does not extract or execute the archive. The only supported payload is the native x86_64 executable, README and Apache-2.0 license. Archival artwork and audio-production modules remain outside the product package.

## Local verification performed

- `python3 -m py_compile tools/release_preflight.py tools/test_release_preflight.py` — passed.
- `python3 -m unittest -v` in `tools/` — 11 tests passed.
- YAML parse of all three workflow files — passed.
- Root CMake configured in an isolated syntax-check project and its `potreby.release-preflight` CTest passed.

The full game build, X11 smoke test, and Reaper reference/VM jobs still require the complete Potreby checkout and a GitHub Actions runner. They have not been represented as locally passing.
