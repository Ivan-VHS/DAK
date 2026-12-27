# Contributing to VentuSample

VentuSample is an offline sample-generation workstation. Preserve deterministic rendering, bounded output sizes, honest audio metadata and the separation between the DSP core and the optional Qt desktop shell.

## Source of truth

- Product scope and supported commands: root `README.md`.
- Native targets, build options and CTest registration: root `CMakeLists.txt`.
- Public audio/data formats: schemas and format documentation.
- Module ownership and signal path: `docs/ARCHITECTURE.md`.
- Architecture decisions: [docs/adr/](docs/adr/README.md); numeric references: [math/](math/README.md).

Use [engineering governance v1](docs/ENGINEERING_GOVERNANCE_V1.md) for SSOT, verification and release policy. CMake owns the actual build; documentation must not introduce parallel build commands or versions.

## Architecture decisions and mathematical traceability

Add or update an ADR when changing DSP ownership, offline pipeline ordering, Qt/core boundaries, plugin lifecycle or audio/pack compatibility. Use `@math-ref MATH-VENTU-<DOMAIN>-<NNN>` only for non-trivial numeric/signal algorithms; record sample rate, channels, numeric precision, clipping/bounds, implementation and deterministic fixtures. Finite property-style tests do not prove universal DSP theorems.

## Before opening a pull request

1. Add a deterministic native test for generator, DSP, validation or export behavior.
2. Keep expensive rendering off the Qt event thread and join worker threads safely.
3. Validate user-controlled settings, buffer sizes, sample rates and file bounds before processing.
4. Do not export machine-specific source-sample paths in portable presets unless explicitly requested by the user.
5. Do not claim copyright, ownership or licence clearance for generated or imported audio.
6. Keep plugin discovery metadata-only unless a reviewed native handler is registered.
7. Update all affected English, Ukrainian, Russian and Simplified Chinese documentation.

## Local verification

~~~sh
cmake -S . -B build -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
git diff --check
~~~

For a portable build without Qt:

~~~sh
cmake -S . -B build-core -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
~~~

## Pull request expectations

Describe the audio path, sample format, numerical limits, seed behavior, thread lifecycle and compatibility impact. Attach only genuine application screenshots; label workflow diagrams as illustrations. Keep claims aligned with [FEATURES.md](docs/FEATURES.md) and [ARCHITECTURE.md](docs/ARCHITECTURE.md).

## Security and rights

To wrap an existing JSON result in the common report metadata contract, run python tools/report_envelope.py --tool ventusample --version VERSION < result.json. Keep the tool-specific payload unchanged. Tests live in tests/test_report_envelope.py.

## Independent approval

All non-trivial changes follow the [PNO independent approval protocol](docs/INDEPENDENT_APPROVAL_PROTOCOL.md). Automated CI success is not independent approval. Reviews count only when they attest the exact current head SHA, declare conflicts and identify concrete evidence. VentuSample changes affecting DSP, buffer safety, native engine, pack schemas or federation use the high-assurance path. Numerical checks and acoustic listening evidence are recorded separately.

## Approval, budget and language policy

Follow [APPROVAL_BUDGET_LANGUAGE_POLICY_V1](docs/APPROVAL_BUDGET_LANGUAGE_POLICY_V1.md). C/C++/C# selection is module- and target-driven; preserve read-only/device or audio/threading boundaries as applicable. Non-zero spending remains disallowed until financial thresholds are explicitly configured. A green CI run is not independent approval.
