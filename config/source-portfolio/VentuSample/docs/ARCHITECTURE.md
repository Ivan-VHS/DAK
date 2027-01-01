# Architecture and audio contract

## Engineering entry points

- [Engineering governance](ENGINEERING_GOVERNANCE_V1.md)
- [Architecture Decision Records](adr/README.md)
- [ADR-0003 — Domain-adapted six-circle architecture](adr/0003-domain-adapted-six-circle-architecture.md) — conceptual ownership and dependency direction for the desktop audio workstation product.
- [Mathematical traceability](../math/README.md)
- [Architectural restructuring program](ARCHITECTURAL_RESTRUCTURING_PROGRAM_V1.md)

**Baseline:** C++20 multitrack DAW graph and deterministic generator · Qt 6 Widgets + Multimedia device adapter · optional Steinberg VST3 effect host · PCM16 WAV/manifest v2.

## Build-level module ownership

| CMake target | Responsibility | Dependency rule |
|---|---|---|
| `ventusample_pytyliki_dsp` | C11 compatibility DSP kernels | Independent low-level offline primitives |
| `ventusample_daw` | Multitrack project graph, transport, take comping, bus mixer, automation and bounded recording capture | Standalone C++20 library; Qt device I/O and optional Steinberg VST3 are outer adapters |
| `ventusample_stochastic_router` | Seeded stochastic plans and offline buffer routing | Uses shared `AudioBuffer`/parameter value types; no generator implementation dependency |
| `ventusample_budget_planner` | Deterministic bounded UAH budget allocation | Standard-library-only C++20 leaf; independent of generator, DSP, plugin host, Reaper and Qt |
| `ventusample_audio_evidence` | Validated signal evidence and canonical JSON | Independent contract library; transitively linked by core for compatibility |
| `ventusample_reaper_bridge` | Optional Reaper expression and selfhood ABI adapter | Links `reaper_ffi` only when `REAPER_SOURCE_DIR` is explicitly supplied |
| `ventusample_core` | Genre-envelope validation, generator, plugin host, quantum audio, mastering, transactions and telemetry | Aggregates DSP, stochastic routing, audio evidence and budget-planner leaves for compatibility; does not link Reaper |
| `VentuSample` | Qt desktop, generator and DAW UI/device adapter | Depends on core, Qt Widgets/Multimedia and optional VST3 host; Qt does not enter portable DSP libraries |

## Six-circle ownership model

The six-circle manifesto is applied as a **domain ownership model**, not as a mandatory directory layout or a claim that every circle already has a separate build target. The detailed decision, non-goals and verification gates are recorded in [ADR-0003](adr/0003-domain-adapted-six-circle-architecture.md).

| Circle | VentuSample responsibility | Dependency boundary |
|---|---|---|
| 0 — Abyss Core | Bounded native audio primitives and reusable DSP kernels | No Qt, filesystem workflow, hardware access or OS services |
| 1 — Ritual I/O | Explicit WAV/pack import-export and peer adapters | Validate untrusted data before processing; no background network transport |
| 2 — Covenant Configuration | Typed parameters, validation, presets, seeds and creative sessions | Explicit versioned state; no implicit process/device snapshot |
| 3 — Pulse DSP | Seeded generation, offline routing, effects and mastering | Bounded offline buffers; no real-time audio-device path |
| 4 — Iron Probe | Signal evidence, diagnostics, quality and telemetry | Measurements report results without silently changing rendered samples |
| 5 — Flow Weave | Qt desktop, DAW transport controls and Qt Multimedia device adapter | Explicit user-started audio I/O; consumes portable graph and does not own DSP/file-format semantics |

The intended dependency direction is from outer circles toward lower-circle contracts. Keep the CMake target graph acyclic, preserve the current C++20 core and bounded C11 compatibility DSP contract, and decompose the aggregate core only when the shared interface and regression evidence are ready. The product is a desktop audio workstation; Ventu uses Qt Multimedia for application-level device streams, not custom drivers or firmware. OS, TCP/IP and secure-boot facilities remain out of scope.

## Cognitive intent–pact workflow

[ADR-0004](adr/0004-user-authorized-intent-pact-architecture.md) translates *The Architecture of the Unseen* into a user-authorized workflow direction. It does not make VentuSample an autonomous agent or replace the Qt desktop.

`explicit intent → typed interpretation → inspectable Pact → policy check → user authorization → allow-listed offline operation → result receipt → optional saved session`

| Cognitive stage | VentuSample mapping | Current maturity |
|---|---|---|
| Sensory Cortex | Explicit in-app UI events, user-entered values, selected assets and requested offline measurements | Existing product inputs; no ambient sensor collection |
| Semantic Weaver | Typed controls, parsers and validated domain values | Existing foundations; no general intent model or LLM |
| Covenant Engine | Versioned Pact with operations, preconditions, risk and confirmation scope | Proposed; not implemented |
| Iron Hand | Existing offline generator, DSP, import/export and session APIs | Bounded operations exist; no autonomous executor |
| Memory Vault | Creative-session data, source provenance, result receipts and future versioned persistence | Partial in-memory/serialization foundations; no durable global journal |

The three laws are engineering constraints: preserve state through bounded staging and explicit recovery; expose the inputs, evidence, policy result and actual outcome; and keep the user in control of permissions and consequential actions. A Pact is data, not executable text. Model output or imported content cannot authorize work. The user approves the exact plan when the risk policy requires a seal; changed preconditions invalidate that approval.

The current `CreativeSession` holds bounded session events and can serialize them canonically, but serialization alone does not establish durable storage. `RuntimeTransaction` stages bounded in-memory state and supports CRC32 validation and rollback, but it is not a persistent audit log and CRC32 is not cryptographic authentication.

No continuous microphone/camera/screen/biometric/global-input capture, background agent, remote inference fallback, shell execution, privileged OS control or arbitrary external script/native loading is enabled by this architecture. The Qt desktop remains the visible interface; contextual plan previews and clarification can be added without removing the GUI.



## Functional layers

| Layer | Responsibility |
|---|---|
| Qt desktop | generator, DAW arrangement/mixer controls, device selection, transport, results/log and preferences |
| Parameters | typed settings, validation, seed, limits |
| Renderer | pattern scheduler, synthesis, stereo float buffers and bounded DAW block graph |
| Asset I/O | PCM16 import, 4-slice chop, pitch resample, WAV export |
| Master | sampler color, linked stereo compression, sample-peak ceiling and opt-in linked lookahead true-peak mastering |
| Manifest | generator settings, stochastic plan, key/mode, peak/RMS/crest, gated integrated LUFS and optional mastering report |
| Plugin host | built-in workflow plugins plus optional Steinberg VST3 audio-effect adapter |
| Tests | Validation, repeatability, variations, WAV round-trip, stochastic DSP, schemas, plugin lifecycle and Quantum DSP checks |

The stochastic router, audio evidence contract, budget planner and optional Reaper adapter have independently linkable targets with directly-owned tests. The budget planner is a standard-library-only C++20 leaf with no dependency on the generator, DSP, plugin host, Reaper integration or Qt; the aggregate core links it publicly only for consumer compatibility. The Reaper bridge is isolated from the offline generator core and is disabled unless its source tree is explicitly supplied. The genre contract remains in `ventusample_core` because its current implementation calls parameter validation and enum-formatting functions still owned by `generator.cpp`; splitting it further requires extracting that shared parameter contract first. See [Source Decomposition v1](SOURCE_DECOMPOSITION_V1.md). The broader core is not yet fully decomposed: generator, quantum audio, plugin lifecycle, mastering and UI integration remain separate future slices. No real-time engine or Qt dependency is implied.

## CRATE hip-hop production route

CRATE (Crate, Rhythm, Arrangement, Texture, Export) maps the existing audio core to a hip-hop beatmaking session. It is a workflow and preset layer, not a new real-time engine.

| Studio room | Existing VentuSample path |
|---|---|
| Crate Scout | Bounded PCM16 WAV import and versioned pack metadata |
| Chop Bench | Four-slice placement and semitone resampling |
| Pocket Engine | BPM, swing, snare offset, triplet rolls and micro-humanization |
| Drum Room | Seeded drum generation and weighted drum voicing |
| Loop Lab | Full Loop, Melody, Drums, Bass and One-Shot Kit generation |
| Arrangement Grid | Bar-based phrases and seeded variations; no full song timeline is implied |
| Texture Rack | 133 typed DSP module identities over 21 reusable kernels |
| Beat Router | Eight-effect deterministic offline routing |
| Mix Booth | Filters, saturation, linked bus compression and peak/RMS/crest checks |
| Pressing Plant | PCM16 WAV output and pack manifests v1/v2 |

CRATE starter presets are stored in `examples/hip-hop-presets/` and use the existing `ventusample.preset.v1` loader. The desktop preset test loads each starter file through the native parser. The suite does not claim automatic BPM/key/transient detection, live recording, VST/AU hosting, LUFS targeting or EBU R128 programme compliance, or a multitrack song-arrangement timeline.

## Stochastic routing

The Audio Suite uses an independent AudioSuiteBuffer contract (stereo float, 8–384 kHz, at most 20 million frames) and a versioned 66-effect catalogue. Parameters are normalized to 0..1 and validated before execution. An effect chain is rendered on a working copy and only committed to the caller buffer when every effect succeeds. WAV import accepts PCM16 mono/stereo up to 128 MiB; mono is expanded to dual-mono. Export writes a new stereo PCM16 RIFF/WAVE file. CINEFORGE separately writes stereo PCM24 or IEEE Float32 RIFF/WAVE at 48/96 kHz.

The offline DSP implementation is scalar and deterministic; its kernels do not require an audio device or network access. The optional Qt desktop Playback Deck is a separate local-file playback adapter using Qt Multimedia and a system output. PCM16 WAV waveform preview reuses the bounded C11 WAV reader. Live-input capture, an in-process real-time DSP callback, multitrack DAW transport, VST3/AU hosting, neural inference and full physical room reconstruction remain out of scope.

## Numeric limits

| Parameter | Range |
|---|---|
| BPM / bars / variations | 60–190 / 1–16 / 1–32 |
| Swing | 50–68% |
| Density / grit / saturation / stereo | 0–100% |
| High-pass / low-pass | 20–300 Hz / 2–20 kHz |
| Snare offset | −30…+30 ms |
| Bus compressor | 1:1–12:1 |
| Sample rate | 22050 / 44100 / 48000 / 96000 Hz |
| Source WAV | PCM16 mono/stereo, 8–192 kHz |
| Source bounds | 128 MiB / 20,000,000 frames |
| Pitch / mix | −12…+12 semitones / 0–100% |

Low-pass must exceed high-pass and stay below 0.49× sample rate. Source transposition uses resampling, not time-stretch.

## Manifest and tonality

| Asset | Key metadata |
|---|---|
| Full Loop / Melody / Bass | selected root + scale |
| Drums | none |
| One-Shot Kit | pitched bass/pluck only |

v2 records `musical_key`, `mode_family` and `scale`; v1 remains supported. Labels describe generation settings, not auto-analysis of imported audio. Existing output files are not overwritten.

Golden Era profile: fixed source-slice order 0–2–1–3; kick/snare-weighted voicing and restrained hats. User BPM, swing and snare offset remain authoritative.

Rendering is offline on a worker thread. No real-time callback or audio-device access is provided.


## Independent budget-planning module

The bounded UAH budget planner is isolated in `modules/budget-planner/` and
built as `ventusample_budget_planner` (C++20). Its public contract is
`<ventusample/budget_planner.hpp>`. The module uses only the C++ standard
library and has no dependency on the audio renderer, DSP, plugins, Qt or the
Reaper bridge. The `ventusample_core` aggregate keeps a public compatibility
link; the focused budget test links directly to the standalone target. The
former source-tree header remains a compatibility shim for existing includes.


## Offline multitrack project layer

See OFFLINE_MULTITRACK_PROJECTS_V1.md for the project package and data contract. The first integrated CRATE arrangement creates independent Drums, Bass and Melody lanes using the existing seeded renderer; additional mono/stereo audio lanes can be added through the project API. A project stores up to 32 tracks and 64 clips per track, clips at a common sample rate, bounded clip offsets, track gain/pan/mute/solo state, generator parameters and MIDI note events. Offline printing creates source clip WAVs, independent stereo stems, a master WAV and a type-1 MIDI arrangement. Package import treats the manifest as data, validates file bounds and symbolic-link boundaries, and never executes project content. It introduces no cloud or paid generation dependency.
