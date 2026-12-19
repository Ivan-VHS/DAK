# Potreby source bundle and active source — v0.6.0

The checksum-verified source-package-v0.5.0.tar.xz.b64 remains the immutable historical baseline. Decode and verify it only for provenance; do not extract it over the active source.

    base64 --decode projects/potreby/source-package-v0.5.0.tar.xz.b64 > projects/potreby/source-package-v0.5.0.tar.xz
    echo "2e1d193ea169747325a1d9607a26e880722b5fd94c4c4373b265f96f3e8d688d  projects/potreby/source-package-v0.5.0.tar.xz" | sha256sum --check
    cmake -S projects/potreby/unpacked-source-v0.5.0 -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
    cmake --build build/potreby --parallel 2
    ctest --test-dir build/potreby --output-on-failure
    projects/potreby/unpacked-source-v0.5.0/release/bin/potreby --self-test

Active 0.6.0 sources live in projects/potreby/unpacked-source-v0.5.0/. The historical directory name is retained to preserve existing repository links; CMake project version and project.json set the release version to 0.6.0.

The active tree contains the C++20/X11 host, fifteen fighter records, fourteen named Library portraits plus procedural Shcherbaty art, nine arenas, Reaper combat/AI/arcade sources and acceptance tests. Requires CMake 3.20+, C++20, X11 and libpng development headers. Reaper acceptance tests still need the Reaper reference runtime.
