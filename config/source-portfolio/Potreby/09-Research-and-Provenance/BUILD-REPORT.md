# Build / test report

Date: 2026-12-24

## Native C++20 / X11 source package v0.4.0

Command:

```sh
cmake -S 02-Current-Source/v0.4.0 -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/potreby --parallel
ctest --test-dir build/potreby --output-on-failure
```

Result: configure PASS, build PASS, CTest 3/3 PASS.

- `potreby.self-test` — Passed
- `potreby.cli-help` — Passed
- `potreby.cli-version` — Passed

Built executable is under `02-Current-Source/v0.4.0/release/bin/potreby`.

## DAK C17 adapter

Compile was attempted, but the integration header `dak/game/engine.h` is not present in the materials. Build therefore remains **NOT VERIFIED** until the matching DAK source tree or public engine ABI headers are supplied.

## Reaper source

Acceptance tests and source modules are present. Reaper reference runtime was not available in the build environment; test execution is **NOT VERIFIED**.

## GUI / OS integration

No real DAK desktop session was available for visual/launcher verification. CMake compilation does not prove runtime integration into DAK.

## Unverified binary

`08-Build-Artifacts/potreby-linux-x86_64-unverified` is an ELF x86-64 binary recovered from the library without a verified version or release provenance. It was not executed.
