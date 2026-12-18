# Potreby source bundle

The checked-in `source-package-v0.3.0.tar.gz` is the complete text-source bundle (C++20/X11 host, Reaper `.rpr` sources/tests, JSON content data, docs, and CMake project). No compiled binary or build directory is included.

1. From the DAK repository root, run `sh projects/potreby/bootstrap.sh`.
2. Build using the three commands printed by the script.
3. Mora's native allowlisted launcher resolves `projects/potreby/release/bin/potreby` only after a local build. It asks the user to start the app; there is no auto-execution.

The native host currently targets Linux/X11. The Reaper 60 Hz combat core is included as source but is not yet bound to the native host renderer/input. Its acceptance tests still require the Reaper runtime. See the project README and status document for exact limits.
