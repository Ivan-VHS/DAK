# Repository engineering instructions — Potreby

## Product identity and source boundaries

Potreby is a native C++20/X11 fighting-game project. The active product is **02-Current-Source/v0.4.0**. The historical C++0.1.0 project under **Potreby/** is an isolated compatibility and conformance target; do not merge its source files, generated data or build outputs into v0.4.0.

Preserve the public game contracts: the 29-fighter roster, the eight-cell combat planner, the deterministic 60 Hz simulation target, versioned fighter/arena data, sprite manifests, atlas slot mapping and release-package identity. Do not claim every motion clip is authored or every animation route is fully populated unless asset validation proves it.

## Native code rules

- Keep the application C++20 and Linux/X11-first. Use the declared CMake targets and the existing source-module boundaries.
- Keep game rules and simulation deterministic; wall-clock time is for presentation scheduling only.
- Treat asset loading as fallible. A missing optional atlas frame must use the documented portrait/vector fallback rather than leave stale or undefined rendering.
- Keep file-system operations error-code aware and use explicit, unambiguous helper names. Avoid helper names that collide with std::filesystem through argument-dependent lookup.
- Keep soundtrack playback as a game presentation feature. Do not introduce a general-purpose DAW, audio-engine or plugin subsystem into this repository.
- Keep package validation and release-manifest identity checks intact. Never weaken checks to make a release green.

## Required validation

From the repository root, run:

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build --build-config Release --output-on-failure --no-tests=error
python tools/validate_data.py
python tools/validate_assets.py --sprite-manifest Manifests/sprite-atlas-manifest.v1.json --audio-manifest Manifests/audio-source-library.v1.json --layer-manifest Manifests/presentation-layers.v1.json --moveset Manifests/default-moveset.v1.json --asset-root .
python tools/validate_ecosystem_calibration.py
python tools/repository_audit.py --check --json-out build/repository-audit.json
~~~

For release work, also build the CMake package and run tools/release_quality.py verify-package plus tools/verify_release.py against the exact archive and executable produced from the same source SHA.

The CI matrix also builds the historical C++0.1.0 tree separately and runs AddressSanitizer/UndefinedBehaviorSanitizer. Do not report those checks as passed unless the matching workflow run is green.

## Documentation and evidence

Keep README claims aligned with the code and CI. Distinguish implemented behavior, optional assets, historical prototypes, missing animation coverage and platform-specific constraints. Update the relevant manifest, schema, tests and docs together whenever a serialized or public contract changes.

Use small, focused changes with regression coverage. Preserve attribution and asset licenses. Never claim a build, benchmark, QEMU run, package verification or sanitizer result that has not actually completed.
