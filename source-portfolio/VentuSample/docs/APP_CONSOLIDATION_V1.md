# VentuSample — application consolidation standard v1

**Status:** repository-specific integration contract and implementation gate. This document records the current application shape and defines how existing working parts become one coherent product without inventing backend parity.

## Product boundary

VentuSample is a deterministic offline audio-generation and sample-production workstation with one creative-session model and a portable rendering core.

Consolidation means one user journey, shared contracts and clear module ownership. It does not mean merging unrelated repositories, rewriting working subsystems, or creating a generic `utils` layer.

## Unified application model

- **Session model:** A session binds seed, style profile, bounded parameters, source material, musical timebase and output intent.
- **CRATE workflow:** Crate → Chop → Pocket → Drum → Loop → Arrangement → Texture → Beat Routing → Mix → Print is the common user journey.
- **Audio core:** C11 DSP primitives and C++20 composition/rendering core own numerical and signal behavior.
- **Desktop:** The Qt 6 workstation composes existing offline operations over one session state; UI controls do not become a second DSP implementation.
- **Pack output:** PCM16 WAV, pack manifest v2, preset/session schemas and analysis measurements form the durable output contract.

## Canonical user workflows

1. Create or open a session with an explicit seed and profile.
2. Import bounded PCM16 source material, inspect it and create slices.
3. Generate and arrange deterministic variations against the musical timebase.
4. Apply offline processing and seeded routing; display peak/RMS/crest/LUFS analysis with stated limits.
5. Print/export WAV assets and a manifest that records seed, profile, processing and provenance.

## Shared contracts

- One session object and versioned preset/session/pack schemas connect all panels.
- DSP math remains in the portable C11/C++20 core; desktop panels orchestrate calls and present results.
- Use the shared tick/frame timebase only where a specific integration has passed timing conformance; preserve existing frame-based paths elsewhere.
- Seeded operations are deterministic; randomness and variation are explicit session inputs.
- Keep stereo linking, saturation, compressor behavior, resampling, loudness gates and export metadata stable.

## Entry points

- Qt 6 workstation (CMake desktop target).
- Portable core build with `VENTU_BUILD_DESKTOP=OFF`.
- Pack/preset/session import and export contracts documented in the repository.

## State and lifecycle

A creative session is the unit of work. Undo/replay must preserve seed, parameter revision, source hashes and stage outputs. Presets are immutable recipes; edits create a new session revision. Render artifacts are written atomically.

## Error and diagnostic contract

Distinguish unsupported audio format, invalid sample rate/channels, duration/frame limit, empty slice, invalid timebase, processing failure and export failure. Show the failed stage and preserve prior outputs.

## Security and side-effect boundary

Offline/local rendering only. Do not silently add network, sample downloads, cloud inference, live device access, VST/AU hosting or real-time DAW transport. Imported media is bounded and validated.

## Verification baseline

- `cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON`
- `cmake --build build-core --parallel`
- `ctest --test-dir build-core --output-on-failure`
- Build and test the optional Qt workstation separately.
- Add deterministic golden audio vectors for every new consolidated workflow.

## Explicit non-goals and unqualified capabilities

- A real-time DAW engine or live-recording system.
- A VST/AU host or hardware driver.
- Cloud generation or third-party sample distribution.
- Musical-timebase integration in every renderer until frame/tick parity is proven.

## Implementation sequence

1. Map every existing generator, DSP effect, analysis operation and export action to a CRATE stage.
2. Introduce a session-level command/result boundary while preserving DSP ABI and current renderer behavior.
3. Connect adjacent stages through typed, versioned intermediate artifacts with provenance.
4. Add golden PCM/metadata tests for full multi-stage sessions with fixed seeds.
5. Expose the workflow in the Qt shell only after core orchestration is testable headlessly.

## Acceptance gate

The application is consolidated only when every advertised operation has one owner, one versioned request/result contract, deterministic error behavior, an explicit state/side-effect policy, tests at the module and end-to-end workflow boundaries, and documentation generated from the actual supported entry points. A manifest or architecture document alone is not evidence that a runtime feature has been implemented.
