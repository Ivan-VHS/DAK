# Potreby reference-runtime roadmap

> **Scope:** this roadmap tracks the retained root-level deterministic runtime/replay research workstream. It does not describe the active game executable. The root CMake project now builds the native tactical game in `02-Current-Source/v0.4.0/`.

This roadmap describes the reference runtime implementation. A checkbox means code or a repeatable check exists; it does not imply a finished product or a DAK production release.

## A — Foundation

- [x] C++20/CMake reference runtime retained.
- [x] `.gitignore`, `.gitattributes`, `.editorconfig` added.
- [x] Architecture and build commands documented for the reference runtime.
- [x] Historical Windows/Linux CI matrix recorded.
- [x] Reference combat tests and resource validators retained.

## B — Authoritative tick

- [x] Fixed 60 Hz integer accumulator.
- [x] Q24.8 fixed-point world coordinate type and documented units.
- [x] 64-bit tick counter and canonical `InputFrame`.
- [x] PCG-XSH-RR 64/32 algorithm with explicit version 1.
- [x] Cadence test for equal elapsed time at 60 and 120 render updates.

## C — Combat foundation

- [x] Frame-based fighter state machine.
- [x] Moveset schema and C++/Python validators.
- [x] Axis-aligned hitbox/hurtbox solver.
- [x] Deterministic pushbox separation.
- [x] Hit-stop counter and boundary regression test.
- [x] Simultaneous-hit trade and out-of-range/vertical-miss scenarios.

## D — Replay

- [x] `.rply` v1 header and explicit little-endian fields.
- [x] Per-tick normalized input recording.
- [x] Deterministic state hash.
- [x] Replay record/playback smoke test in the reference test suite.
- [x] First-difference CLI tool.

## E — Reference presentation and resources

- [x] CPU pixel canvas and HUD snapshot interface.
- [x] Camera layer records and optional integer optical pass.
- [x] PCM16 integer mixer with per-voice envelopes.
- [x] Atlas, presentation-layer, moveset and WAV source-manifest validators.
- [ ] Production host audio decoder/device adapter.
- [ ] Connection of this reference runtime to a supported host renderer.

## F — Showcase and release cycle

- [x] Historical reference-runtime build/test commands retained.
- [x] Issue and pull-request templates.
- [x] CPack packaging support for the reference runtime.
- [ ] Final art and visual regression pipeline.
- [ ] Production integration with the Reaper reference runtime.

## Current boundary

The items above describe a preserved engineering workstream. The active native product is a separate tactical game target; it is Linux/X11-only, and its limits are documented in the root README and `02-Current-Source/v0.4.0/README.md`.
