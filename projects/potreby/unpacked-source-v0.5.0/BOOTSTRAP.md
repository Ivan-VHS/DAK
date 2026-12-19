# Potreby active source — 0.6.0

The directory name unpacked-source-v0.5.0 is preserved to avoid breaking old source links. Its CMake project version is 0.6.0 and it is the active editable implementation.

From the DAK repository root, verify the immutable historical package if needed, then build the active source tree:

    cmake -S projects/potreby/unpacked-source-v0.5.0 -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
    cmake --build build/potreby --parallel 2
    ctest --test-dir build/potreby --output-on-failure
    projects/potreby/unpacked-source-v0.5.0/release/bin/potreby --self-test

Requires CMake 3.20+, C++20, X11 and libpng development headers. The Reaper acceptance suite requires the Reaper reference runtime and is not included in native CTest.
