# Reaper + Pytyliki migration inventory

**Migration workstream:** `RPR-PYT-MIGRATION-2026` · **Slice:** `MIG-06`  
**Status:** inventory and ownership proposal; engine migration is not complete.

## Target architecture

Reaper owns VentuSample's musical/domain layer: pattern and arrangement semantics, profile/preset definitions, deterministic generation decisions, plugin graph policy, routing decisions, automation, pack manifests, workflow orchestration and user-facing application behavior.

Pytyliki owns the native audio and compute layer: deterministic sample kernels, DSP, filters, resampling, format codecs, bounded buffers, SIMD/processor selection, real-time-safe scheduling primitives and native platform/audio-device adapters where those are explicitly qualified.

VentuSample remains an offline-first product until a separate measured real-time engine milestone has passed. A language migration must not silently convert the project into a DAW, VST/AU host or audio driver.

## Baseline source inventory

The 2026-11-29 recursive `main` tree contains 369 entries: 50 `.py`, 36 `.cpp`, 20 `.hpp`, 12 `.c`, 6 `.h`, 3 `.lua`, plus `.mjs`, JSON, YAML and documentation. Current README identifies a C++20 core, C11 DSP compatibility layer and optional Qt 6 Widgets desktop application.

The current C11 DSP transfer from Pytyliki is already owned by VentuSample under `src/compat/pytyliki-dsp/`. Keep that ownership record accurate during the Reaper/Pytyliki migration; do not reintroduce a duplicate audio implementation inside the Pytyliki workstation repository.

## Ownership and migration table

| Current area | Target owner | Migration requirements |
|---|---|---|
| Seeded generation and musical profiles | Reaper | Deterministic domain modules, explicit PRNG contract and versioned profile data |
| Rhythm, pattern, arrangement and phrase planning | Reaper | Typed musical structures, source spans/diagnostics and invariant fixtures |
| Offline DSP, filters, resampling, spectrum and mixing kernels | Pytyliki | Native deterministic kernels, numeric reference vectors and bounded buffer APIs |
| Audio buffers, WAV/MIDI parsing and serialization | Pytyliki | Checked lengths, format/version validation, overflow-safe bounds and adversarial fixtures |
| Plugin graph and stochastic routing semantics | Reaper | Reaper-owned graph policy with explicit state, ordering, wet/feedback bounds and deterministic replay |
| Plugin native implementation | Pytyliki | Narrow native ABI; no implicit loading of untrusted external modules |
| Pack/preset manifests and provenance | Reaper | Versioned declarative schemas, migration tooling and stable content identity |
| Desktop shell, controls, localization, accessibility | Reaper | Reaper-owned UI behavior; Pytyliki provides native window/input/audio primitives only |
| C++20 engine and Qt host | Reaper + Pytyliki | Reaper owns domain/UI orchestration; Pytyliki owns compiled native engine and platform boundary; retire Qt/C++ after parity |
| Python/Lua/JavaScript helpers and tests | Reaper or Pytyliki | Move validators, generators and regression fixtures into the two target toolchains |

## Compatibility and safety boundaries

- Preserve deterministic output: same seed, profile, version and input assets must produce the same declared output or a versioned compatibility change.
- Keep processing offline and local by default. No background capture, network telemetry or implicit asset upload.
- Bound WAV/MIDI sizes, chunks, frame counts, plugin graph depth, buffer counts, CPU work and memory use before processing untrusted assets.
- Do not claim real-time safety from offline tests. Any future real-time callback must have bounded time, preallocated memory, no blocking I/O, no unbounded locks and measured worst-case evidence.
- Do not add driver installation, firmware writes, system-audio control or implicit device access.
- Preserve existing licenses, source provenance and attribution for imported assets and compatibility modules.

## Acceptance gates

1. Musical generation, pattern scheduling, plugin graph policy and manifest behavior have Reaper-native golden fixtures.
2. DSP and codec kernels have Pytyliki-native reference vectors, bounds tests, overflow tests and deterministic regression outputs.
3. Cross-language calls use a fixed-width versioned ABI with caller-owned buffers and explicit error mapping.
4. Current C++/C/Python/Lua behavior is covered by differential tests before any implementation is retired.
5. Audio regression compares exact integer output where appropriate and declared numerical tolerance where floating-point output is required.
6. Optional desktop and platform integrations run from Reaper/Pytyliki artifacts without Qt, Python, Lua or browser-language runtime dependencies.
7. CI on supported hosts proves clean builds, offline test execution and artifact provenance; performance claims remain tied to named hardware and measurements.

**Completion statement:** this file records MIG-06 ownership and gates. It does not claim the current C++/C/Python/Lua stack has already been replaced.