# NEXT-10 — VentuSample backend standard consolidation

**Repository:** Ivan-VHS/VentuSample
**Branch:** feat/backend-contract-consolidation-2026-12-04
**Status:** In progress — copied generic standard replaced by an audio-specific entry point on the working branch.

## Known / Inferred / Unknown

### Known
- The local backend standard was an exact duplicate of DAK's shared generic backend standard.
- `docs/ARCHITECTURE.md` records native C++20 scalar offline rendering, Qt separation, independent module targets, bounded WAV/PCM formats and versioned manifests.
- The architecture explicitly excludes real-time audio callbacks, audio-device access and full DAW plugin hosting.
- The Reaper bridge is opt-in and does not belong to the core renderer.

### Inferred
- The shared generic requirements should be canonical in DAK while VentuSample retains an audio-specific page with numeric and DSP invariants.
- The next implementation slices should target remaining core decomposition only when ownership and direct-link tests can prove the new boundary.

### Unknown
- Required GitHub Actions results for this branch are not yet available.
- Cross-compiler/architecture bit-identical DSP output is not assumed; the actual tolerances remain algorithm-specific.

## Ten-stage rolling forecast

| # | Outcome | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect CMake targets, architecture, tests and backend profile | Actual target ownership and documented product limits inspected | Do not trust copied generic requirements over native architecture | High | Verified — 2026-12-04 |
| 2 | Confirm DAK as canonical owner of common backend requirements | Canonical link and project profile paths resolve | Keep project-specific addenda local | High | Verified — 2026-12-04 |
| 3 | Replace duplicate generic document with audio-specific entry point | Document captures offline renderer, Qt boundary, Reaper optionality, fixed-seed behavior and bounded transactions | Avoid claiming real-time or plugin-host capabilities | High | In progress — committed on branch |
| 4 | Preserve the existing CMake module ownership map | No CMake targets or public APIs changed by this docs slice | Avoid introducing unnecessary target restructuring | High | Ready |
| 5 | Run focused unit and DSP tests | Native tests pass on current toolchain | Exact build command/toolchain may be runner-specific | High | Predicted |
| 6 | Run CMake build and CTest for supported configuration | Build and tests pass with documented optional dependencies | Qt may be absent; mark skipped rather than passed | Medium | Predicted |
| 7 | Run backend profile and architecture validation | Profile evidence paths resolve and claims remain narrow | Remote CI evidence required | High | Predicted |
| 8 | Evaluate next core extraction from ARCHITECTURE.md | A candidate has single ownership and direct-link tests before extraction | Keep current module boundaries if extraction would only reshuffle files | Medium | Predicted |
| 9 | Review diff and open focused PR | Only local standard/plan docs changed | Protected branch/check requirements | High | Predicted |
| 10 | Merge only after required checks and refresh DSP backend roadmap | CI evidence recorded; next code slice has a testable acceptance contract | Do not infer real-time engine readiness | High | Predicted |

## Current branch evidence

- `docs/BACKEND_ENGINEERING_STANDARD.md` now delegates common rules to DAK v1.1 and records VentuSample's native audio backend boundary.
- No C++ source, DSP algorithm, public header, CMake target, manifest schema or runtime behavior was changed.
