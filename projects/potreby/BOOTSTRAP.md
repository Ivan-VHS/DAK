# Potreby source bundle — import and build

The complete v0.3.0 source snapshot is committed in this repository at `projects/potreby/source-package-v0.3.0.tar.xz`. A recovery copy is also in ChatGPT Library at `/Potreby/Source 0.3.0`.

The archive contains the full native C++20/X11 host, Reaper `.rpr` simulation/AI/arcade modules, fighter/arena JSON, tests and project documentation. It contains no compiled executable or build directory.

From the DAK repository root, expand and build it with:

```sh
tar -xJf projects/potreby/source-package-v0.3.0.tar.xz -C projects/potreby
cmake -S projects/potreby -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/potreby --parallel
ctest --test-dir build/potreby --output-on-failure
```

The source archive was verified from a clean extraction: native CMake build succeeded, CTest passed 3/3, and `--self-test` verified exactly two fighters and nine arenas.

The native host currently targets Linux/X11. The Reaper 60 Hz combat core is included as source but is not yet bound to the native renderer/input. Its acceptance tests require the Reaper runtime and remain authored-but-not-run. Mora's allowlisted QProcess launcher remains user-initiated and resolves only to a package-contained executable.
