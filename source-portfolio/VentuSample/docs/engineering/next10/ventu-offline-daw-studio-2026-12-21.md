# Ventu Offline DAW Studio — NEXT-10 Forecast

**Date:** 2026-12-21  
**Repository:** Ivan-VHS/VentuSample  
**Branch:** feat/ventu-offline-daw-studio  
**Primary workstream:** Domain & Integration Engineering  
**Delivery boundary:** local, deterministic offline production. No live hardware capture/playback, device-driver work, real-time hosting, or VST/AU loading is claimed.

## Outcome

Add an integrated DAW workspace to VentuSample: versioned project model, multitrack audio and MIDI arrangement, note editing, mixer controls, automation, built-in offline effects, WAV mixdown, MIDI export, save/load, and automated tests. Reuse the existing musical clock, 66-effect Audio Suite, WAV importer, and offline DSP. Preserve existing generator and pack behavior.

## Known / Inferred / Unknown

- **Known:** VentuSample is a C++20/C11 project with a Qt 6 Widgets desktop target, a bounded musical timeline at 960 PPQ, a 66-effect offline Audio Suite, WAV loading, and deterministic DSP tests.
- **Known:** Repository policy keeps VentuSample offline-first and explicitly forbids unverified live device, real-time DAW, or VST/AU-host claims.
- **Inferred:** The new studio can reuse the existing project and DSP stack without replacing the generator or migrating its public contracts.
- **Unknown:** Qt 6 availability and desktop build status on the current runner; actual user hardware/audio-device integration is outside this task.

## Ten-stage rolling horizon

| # | Outcome | Dependency / acceptance gate | Risk and contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Freeze scope and inspect architecture, trust boundaries, build graph and audio contracts. | Repository policy and code inspected; scope stays offline. | Avoid widening into device/driver/host work. | High | Verified |
| 2 | Add bounded project, track, audio-clip, MIDI-clip, automation and mixer contracts. | Unit tests reject malformed IDs, invalid timing, oversized collections and invalid parameter values. | Reuse the existing musical timeline; avoid a second clock model. | High | Ready |
| 3 | Implement offline arrangement rendering and deterministic built-in MIDI voice rendering. | WAV fixture renders at expected frame count; mute/solo/gain/fade and automation tests pass. | Fail closed on unsupported media and resource bounds. | Medium | Predicted |
| 4 | Implement project WAV export at PCM16, PCM24 and Float32. | Header, format, byte-count and sample round-trip tests pass. | Bound RIFF size and reject non-finite input. | High | Implemented — CI verification pending |
| 5 | Implement Standard MIDI File type-1 export and note/tempo/meter mapping. | Parse exported file with the existing MIDI parser; verify notes and metadata. | Keep PPQ and event ordering stable. | High | Implemented — CI verification pending |
| 6 | Build Qt arrangement canvas, track inspector, piano-roll editor and effect/automation controls. | Desktop target compiles; canvas selection/move and note editing remain within project bounds. | If Qt is unavailable in CI, preserve core tests and mark UI build unverified. | Medium | Implemented — CI verification pending |
| 7 | Add versioned project save/load and schema-level validation. | Save → load → canonical project equality; reject unsupported schema and malformed values. | No silent recovery from malformed projects. | Medium | Implemented — CI verification pending |
| 8 | Integrate the studio into the existing desktop entry point. | New DAW menu action opens the studio; original generator flow still builds. | Keep integration additive and avoid changing existing menus. | High | Implemented — CI verification pending |
| 9 | Add docs, regression tests and build/CI wiring; audit resource and signal boundaries. | Exact build/test commands recorded; no unsupported realtime/plugin-host claims. | Mark unavailable platform checks NOT RUN. | High | Implemented — CI verification pending |
| 10 | Review branch diff, inspect CI evidence, create a reviewable PR and refresh the horizon. | Diff is focused; checks and limitations are reported accurately. | Do not merge around branch protections or claim unobserved tests. | High | Draft PR #517 open — verification pending |

## Initial acceptance boundary

Implemented means source and UI code exist and are integrated. Verified means an exact test/build command was actually run and passed. Not verified means the environment or required target was unavailable. This feature remains an offline workstation until a separately specified and verified audio-device subsystem exists.

## Current delivery receipt

- **Branch:** `feat/ventu-offline-daw-studio`.
- **Review:** Draft PR #517 (`https://github.com/Ivan-VHS/VentuSample/pull/517`).
- **Implementation:** engine, deterministic tests, Qt Session Studio integration, versioned project files, effect rack and rendered-file audition are present on the branch.
- **Verification:** earlier CI attempts exposed and prompted fixes for C/C++ linkage and Qt API use; runs cancelled during subsequent branch updates are not passing evidence. Only a completed run against the final branch SHA may be marked verified.
