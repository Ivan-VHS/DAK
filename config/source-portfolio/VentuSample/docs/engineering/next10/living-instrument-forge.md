# NEXT-10 — Living Instrument Forge

**Task:** integrate deterministic procedural instruments into VentuSample.

## Known / Inferred / Unknown

- Known: VentuSample owns offline audio/DSP and maintains a C++20 domain core.
- Known: the existing generator already schedules melodic and MIDI note events.
- Inferred: seed-stable patches with per-note articulation can improve the perceived life of generated parts without changing their timing.
- Unknown: subjective quality across genres and listening systems requires human listening review; a full desktop build depends on the available Qt toolchain.

## Rolling stages

| # | Deliverable | Acceptance gate | Confidence | Status |
|---|---|---|---|---|
| 1 | Inspect ownership, schema, generator and tests | Repository contracts reviewed | High | Verified |
| 2 | Implement bounded instrument models and patch forge | Standalone C++20 tests pass | High | Verified |
| 3 | Add Instrument seed domain | Deterministic seed derivation preserved | High | In progress |
| 4 | Route melodic addTone calls through forge | render() and MIDI event schedule preserved | High | Predicted |
| 5 | Add manifest provenance and schema support | Pack metadata matches v2 schema | High | Predicted |
| 6 | Wire core and test targets in CMake | Configure/build sees the new files | High | Predicted |
| 7 | Add direct and generator integration tests | Models, determinism, bounds and render output pass | High | Predicted |
| 8 | Run focused tests and relevant CTest suite | Exact command and output recorded | Medium | Predicted |
| 9 | Document API, models and offline-only boundary | Documentation agrees with implementation | High | Predicted |
| 10 | Review diff and commit | No unrelated changes; commit SHA recorded | High | Predicted |

**Risks:** bound total voice work; preserve the previous output on failure; retain the prior oscillator as fallback; do not advertise realtime/VST/AU behavior.

**Compatibility:** existing Timbre, render(), AudioBuffer, MIDI events and export interfaces remain unchanged.
