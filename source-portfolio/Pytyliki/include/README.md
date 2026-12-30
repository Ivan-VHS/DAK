# Public Headers

The existing C11 targets currently publish their header surface from `src/` through the target include directories in the root `CMakeLists.txt`. This directory reserves the canonical public include root for an incremental, ABI-reviewed header export.

## Migration boundary

- Do not copy headers here merely to satisfy layout checks; duplicate declarations can drift.
- Move or wrap a header only together with its CMake include paths, downstream consumers and ABI/conformance tests.
- Until that migration is reviewed, `src/*.h` remains the authoritative header source.
- New public headers should be introduced here first and exported with target-level `PUBLIC` include paths.

This keeps the repository layout explicit without introducing duplicate interfaces.
