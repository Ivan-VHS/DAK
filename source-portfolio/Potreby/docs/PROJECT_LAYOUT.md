# Repository layout and active build

## Single active product

The root CMake project builds exactly one game executable: `potreby`, sourced from `02-Current-Source/v0.4.0/source/main.cpp`. The selected gameplay loop is the tactical ten-input / eight-cell resolver described by the product canon.

## Preserved engineering material

The former root-level C++ runtime/replay library and the Reaper integration files are retained as engineering references. They are not additional default game executables. The real-time Reaper path remains a separate prototype and is not claimed as the canonical shipped game loop.

## Preserved archives

Dated art, historical source snapshots, old application ZIPs, manifests and research files remain available for provenance. Do not add archival executables to the active build or treat a file labelled `unverified` as a release artifact.

## Binary packaging boundary

The build package contains the native executable, README and Apache License 2.0. Historical portrait art and other media are not bundled until their individual redistribution rights are verified. Fighter-select/gallery tiles use a built-in monogram fallback when no local atlas is available.

## Platform boundary

The active native host is Linux/X11 and requires X11 plus libpng at runtime. Automated checks validate compilation, command-line behavior and the native game self-test. They do not certify a DAK desktop integration or a Windows/macOS host.
