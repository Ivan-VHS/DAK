# Apply Potreby 0.4.0 to Ivan-VHS/DAK

This package is a project-scoped replacement for `DAK/projects/potreby/`.
It is **not** a replacement for the whole DAK repository.

## Safe application

1. Make a backup or commit the current `projects/potreby/` directory.
2. Extract this archive at the root of the DAK checkout. It contains the path `projects/potreby/`.
3. Review the diff before committing. Do not overwrite unrelated DAK paths.
4. Build and run the checks from the DAK root:

```sh
cmake -S projects/potreby -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/potreby --parallel
ctest --test-dir build/potreby --output-on-failure
projects/potreby/release/bin/potreby --self-test
projects/potreby/release/bin/potreby --version
```

Requires CMake 3.20+, a C++20 compiler, and X11 development headers.

## Offline contract

The game does not require a network connection, account, cloud save, matchmaking, or remote service. Profiles, campaign progress, and the last local replay are stored locally. See `projects/potreby/docs/offline-architecture.md`.

## Important maturity boundary

The native C++20/X11 executable remains the existing tactical ten-input/eight-cell host. The separate Reaper `.rpr` source defines the intended deterministic real-time 60 Hz combat core, but its native host scheduler/input/renderer bridge is not complete. The Reaper runtime acceptance suite was not run in the packaging environment. Do not mark that bridge or final sprite pipeline as complete based on the native CTest results.

## Package contents

- `projects/potreby/source/`: native host and offline persistence implementation.
- `projects/potreby/reaper/`: deterministic Reaper combat source and acceptance tests.
- `projects/potreby/data/`: canonical Ivan/Mora roster and nine arenas.
- `projects/potreby/tests/`: native persistence regression tests.
- `projects/potreby/docs/`: offline architecture, controls, visual standard, status, roadmap and replay verification capture.
- `projects/potreby/release/bin/potreby`: built native executable for the packaging environment; rebuild on the target platform before release.
