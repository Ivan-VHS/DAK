# VentuSample Architectural Restructuring Program v1

**Status:** stochastic routing and four additional C++ domain/runtime leaf libraries staged in PR; the wider audio-core remains partially aggregated and CI is pending.  
**Review basis:** C++20/Qt 6 source tree, offline audio contract and tests inspected on 2026-12-02

## Mission

Separate the deterministic audio-generation core, reusable DSP kernels, offline render pipeline, file/pack contracts, plugin lifecycle and Qt presentation. The DSP core must be usable and testable without a desktop session.

## Non-negotiable invariants

- Preserve the offline-rendering product boundary; this is not a real-time DAW host.
- Seed + variation index must keep deterministic output for a fixed versioned profile.
- Preserve sample-rate, channel, clipping, numeric-limit, WAV/PCM16 and manifest semantics.
- The DSP/generator core must not depend on Qt Widgets. GUI code depends inward on public core APIs.
- Plugin loading is explicit and bounded; no untrusted plugin code is implicitly executed.
- Reaper exchange remains a versioned pack/manifest contract and does not mutate exported WAV assets.

## Observed structural baseline

The C++20 source tree is currently mostly flat and includes generator, mastering, stochastic routing, quantum/offline audio, diagnostics/evidence/telemetry, genre contracts, plugins, preset storage, Reaper expression adapters and Qt window/UI modules. Tests cover deterministic generation, DSP, mastering, plugins, presets, WAV behavior, schemas and GUI behavior.

## First source-level decomposition — staged in PR

The stochastic router now has an independently linkable CMake target and directly-owned test:

- `ventusample_stochastic_router` owns seeded route planning and offline buffer routing.
- `ventusample_genre_contract` deliberately remains inside `ventusample_core`: its current implementation calls `validate(Parameters)` and `toString(Style)`, both still owned by `generator.cpp`. Extracting it as a standalone target without first extracting a shared parameter-contract module would create a circular dependency or an invalid unresolved link.

`ventusample_core` links the stochastic router as a public dependency to preserve existing application linkage. The router test links directly to its owning library. The genre-contract test remains linked to the aggregate core until the parameter-contract dependency is inverted in a separate slice. Sanitizer options cover the new standalone target.

The main generator, genre parameter contract, quantum-audio pipeline, mastering, plugin lifecycle and Qt application remain larger components for later evidence-led extraction. No DSP algorithm, render ordering, seed handling, audio buffer layout or pack schema is changed. Windows CI had correctly exposed the original invalid genre split; the PR now records and avoids that false boundary.

## Second source-level decomposition — staged in PR

Four additional source responsibilities now have independent static-library targets and direct tests:

- `ventusample_occasion_planner` — pure bounded allocation and arrangement planning.
- `ventusample_atomic_quantum` — bounded state-vector operations and deterministic transforms.
- `ventusample_careguard` — pure guard/policy decisions.
- `ventusample_audio_telemetry` — independent atomic render/callback telemetry.

The existing `ventusample_core` remains the compatibility aggregate and links these four modules with explicit PUBLIC edges. Their focused tests link directly to the owning targets. `audio_diagnostics` deliberately stays in core because it consumes `AudioBuffer` from `generator.hpp`. Preset storage also stays in core because it calls generator-owned parameter validation and enum formatting. Plugin manager remains with built-in plugin registration and its shared lifecycle contract.

No DSP ordering, buffer layout, deterministic seed contract, preset schema, sample rate, WAV output or real-time claim is changed. The offline renderer remains offline. This is a bounded build-graph split, not a claim that the full generator/plugin/quantum/mastering system is finished.

## Target component boundaries

| Component | Candidate modules | Dependency rule |
|---|---|---|
| Domain and profiles | genre contract, preset model, pattern/arrangement descriptors | no Qt or file-system side effects |
| Generation and orchestration | generator, stochastic router, deterministic variation planning | consumes explicit seed/profile/input |
| DSP kernels | reusable filters, dynamics, resampling and audio primitives | pure bounded audio transforms |
| Offline pipeline | quantum audio chain, mastering, analysis/evidence | ordered processing over owned buffers |
| File and pack adapters | WAV import/export, manifest/schema validation, Reaper exchange | outer boundary; no DSP policy hidden in serialization |
| Plugin subsystem | discovery, lifecycle, metadata and capability validation | isolated behind explicit plugin contract |
| Presentation | main window, dialogs, motion, UI/UX and theme | invokes core services; never owns DSP state transitions |

Actual module assignment must follow include graphs, call sites and tests; these names are a proposed taxonomy, not a directive to split every file.

## Reconstruction sequence

1. Map each public header, implementation unit, CMake target, Qt include, mutable state owner and test.
2. Record deterministic render fixtures and baseline WAV hashes/metadata for fixed seed/profile pairs.
3. Extract domain types and validation from GUI classes; define ownership/lifetime of audio buffers.
4. Isolate reusable DSP kernels from chain orchestration and mastering policy.
5. Place WAV/manifest I/O and Reaper adapters at pipeline edges.
6. Keep plugin discovery/lifecycle separate from the render loop and validate all plugin metadata before activation.
7. Make the non-Qt core build and test independently where the current CMake design allows.
8. Update architecture, dependency and pack-contract documentation from the verified target graph.

## Priority seams

- `generator` versus `mainwindow` and preset/UI state.
- DSP kernels versus `stochastic_router` and `quantum_audio` orchestration.
- Offline render versus mastering/evidence/telemetry.
- Plugin manager versus processing chain.
- WAV/pack serialization versus DSP data structures.
- Reaper expression/pack adapter versus audio generation internals.

## Acceptance gates

- Fixed-seed regression fixtures remain deterministic within the documented numeric contract.
- Core DSP/generation tests run without Qt or a desktop.
- No Qt headers/types cross into the DSP core public API.
- PCM16/WAV round-trip, clipping/bounds, sample-rate and manifest-schema tests pass.
- Plugin failure, invalid metadata and resource-limit cases fail closed.
- Reaper pack audit validates a read-only export and does not mutate audio assets.

## Explicitly out of scope

No real-time engine, VST/AU host, automatic BPM/key/transient detector, mass class rename, or DSP rewrite without a scalar/reference baseline.
