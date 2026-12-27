# VentuSample engineering governance v1

## Source of truth

| Topic | Source of truth |
|---|---|
| Product scope and quick start | root `README.md` |
| Native build targets, options and tests | root `CMakeLists.txt` |
| DSP/generator ownership and numeric limits | `docs/ARCHITECTURE.md` and focused DSP contracts |
| Public C++/C interfaces | headers under `src/` and deterministic native tests |
| Python build/verification tools | root `pyproject.toml` and their actual script entry points |
| Architecture decisions | [ADRs](adr/README.md) |
| Formula-to-code traceability | [math index](../math/README.md) |
| CI gates | `.github/workflows/` |

Do not duplicate CMake options, Qt versions, compiler requirements or commands in separate configuration files. Update the owning manifest/build file first, then README/CONTRIBUTING and workflows.

## Local verification

Portable offline core build and tests:

```sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
```

Qt desktop build and tests require Qt 6 Widgets:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

CMake owns target registration and optional platform behavior. If Qt is unavailable, the desktop target is skipped or disabled; do not treat a successful core build as a successful desktop build.

## Component ownership

- Domain profiles and parameters define inputs and validation; they do not perform file I/O.
- Generator and stochastic planner own deterministic event/topology planning from explicit inputs.
- Reusable DSP kernels transform bounded audio buffers without depending on Qt.
- Offline pipeline owns ordering, intermediate buffers and mastering policy.
- WAV, pack manifest and Reaper adapters are I/O boundaries.
- Plugin discovery/lifecycle is explicit and does not bypass processor resource or buffer contracts.
- Qt presentation consumes the public core surface and owns interaction, not DSP state semantics.

## Mathematical traceability

Use selective `@math-ref MATH-VENTU-<DOMAIN>-<NNN>` references for non-trivial DSP, resampling, numeric and deterministic-routing algorithms. Each record names sample rate, channels, numeric domain, precision, clipping/rounding, buffer limits, implementation and regression fixtures. Ordinary parameter forwarding and UI code do not need theorem IDs.

Property-style tests should generate bounded seeds/parameters and verify determinism, valid ranges, buffer bounds, clipping and scalar/reference agreement. They do not prove a universal signal-processing theorem. Any audio-quality claim must state the exact measurement performed; sample peak is not true peak, and neither is LUFS certification.

## File hygiene and docs as code

UTF-8/LF/final newlines are canonical. Binary audio, images and build outputs are classified by `.gitattributes` and excluded by `.gitignore`. Do not commit generated sample packs, large intermediate renders, local sample paths or machine-specific user data without an explicit asset decision.

Examples and Mermaid diagrams in docs must be validated against actual offline pipeline behavior. No documentation should describe the engine as a DAW, VST/AU host, live-capture app or automatic genre/BPM/key recognizer unless the implementation and tests prove that scope.

## Security, dependencies and release

Secret scanning checks full Git history on PRs, mainline pushes and weekly. Dependabot proposes Actions/Python updates. Review versions against the supported CMake, compiler, Qt and Python environments. Use Conventional Commits; changelog entries represent shipped behavior. SemVer applies to published release artifacts.

## Merge policy

Existing required quality, native-engine, desktop and review gates remain authoritative. Auto-merge may be requested only when current-head checks succeed and configured approvals are complete. A repository-local JSON ruleset is not a remote GitHub branch-protection mutation.
