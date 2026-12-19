# Potreby source bundle — v0.5.0

The canonical package is `projects/potreby/source-package-v0.5.0.tar.xz`. It includes the C++20/X11 host, all 15 fighter records, 14 library portraits plus the procedural Shcherbaty badge, nine arenas, Reaper combat/AI/arcade sources and acceptance tests.

From the DAK repository root:

```sh
tar -xJf projects/potreby/source-package-v0.5.0.tar.xz -C projects/potreby
cmake -S projects/potreby -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/potreby --parallel 2
ctest --test-dir build/potreby --output-on-failure
projects/potreby/release/bin/potreby --self-test
```

Requires CMake 3.20+, C++20, X11 and libpng development headers. The Reaper acceptance suite needs the Reaper reference runtime and is not included in native CTest.
