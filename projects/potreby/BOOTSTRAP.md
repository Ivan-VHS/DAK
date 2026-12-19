# Potreby source bundle — v0.5.0

The canonical source snapshot is stored as `projects/potreby/source-package-v0.5.0.tar.xz.b64` because this repository update uses the GitHub UTF-8 contents interface. Decode it to the archive path before extraction:

```sh
base64 --decode projects/potreby/source-package-v0.5.0.tar.xz.b64 > projects/potreby/source-package-v0.5.0.tar.xz
tar -xJf projects/potreby/source-package-v0.5.0.tar.xz -C projects/potreby
cmake -S projects/potreby -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/potreby --parallel 2
ctest --test-dir build/potreby --output-on-failure
projects/potreby/release/bin/potreby --self-test
```

The archive contains the C++20/X11 host, all fifteen fighter records, fourteen named Library portraits plus the procedural Shcherbaty badge, nine arenas, Reaper combat/AI/arcade sources and acceptance tests. Requires CMake 3.20+, C++20, X11 and libpng development headers. Reaper acceptance tests require the Reaper reference runtime.
