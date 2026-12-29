# ADR-0003: Domain-adapted six-circle architecture

- **Status:** Accepted
- **Date:** 2026-12-05
- **Scope:** VentuSample architecture, dependency ownership, implementation and verification
- **Source:** supplied *VENTU: Architectural Manifesto & Implementation Blueprint*, adapted to the repository's existing product and language contracts

## Context

The supplied manifesto establishes a six-circle dependency model and five useful engineering disciplines: visible side effects, removal of confirmed dead code, deterministic behavior, validation at trust boundaries and concise rationale.

Its literal implementation blueprint does not match VentuSample. The repository is an offline audio-generation and DSP workstation with a C++20 core, bounded C11 compatibility DSP, an optional Qt 6 desktop, CMake/CTest and versioned WAV/pack contracts. The current product contract explicitly excludes hardware drivers/control, interrupt handling, a general-purpose kernel, real-time playback, live capture, implicit network telemetry and automatic native-library loading.

The repository also already has binding architecture decisions:
- [ADR-0001](0001-offline-core-and-qt-boundary.md) keeps Qt presentation separate from the portable offline core and bounds the C11 DSP interfaces.
- [ADR-0002](0002-deterministic-dsp-and-pack-compatibility.md) defines deterministic render inputs and protects numeric, audio and pack compatibility.
- `AGENTS.md`, `project-contract.json`, `.vhs/language-profile.v1.json`, `CMakeLists.txt` and [engineering governance](../ENGINEERING_GOVERNANCE_V1.md) remain the relevant source-of-truth contracts.

A literal adoption of the supplied directory tree, C17-only implementation, hardware/interrupt layer, TCP/IP stack, secure boot, AES/TLS services, custom Makefile or not-yet-implemented SAMBU toolchain would contradict these existing contracts or claim capabilities the product does not provide.

## Decision

Adopt the six circles as a **conceptual ownership and dependency model**, translated to the offline audio domain. The circles do not require six new directories, six one-to-one CMake targets, a wholesale source move or a new runtime. The current repository hierarchy and CMake target graph remain authoritative.

### Six-circle mapping

| Circle | Domain responsibility | Existing implementation evidence | Boundary |
|---|---|---|---|
| **0 — Abyss Core** | Bounded numeric primitives, audio-buffer contracts, low-level sample operations and reusable DSP kernels | `ventusample_pytyliki_dsp`; `src/native_dsp/`; compatibility DSP sources; shared audio value/buffer types | No raw hardware access, MMIO, DMA, interrupt handlers, kernel memory manager, device drivers or OS services |
| **1 — Ritual I/O** | Explicit local asset and interchange boundaries: WAV import/export, sample-pack manifests and opt-in peer adapters | WAV/pack paths in the core; `schemas/ventusample.pack.v1.schema.json`, `schemas/ventusample.pack.v2.schema.json`; Reaper bridge and integration contracts | Treat imported files and manifests as untrusted; enforce format, path, chunk, size and frame limits before processing. No network stack or background upload |
| **2 — Covenant Configuration** | Typed render parameters, validation, presets, deterministic seed/version inputs and creative-session state | `src/genre_contract.*`, `src/generator.hpp`, `src/creative_session.*`, `src/preset_store.*`, versioned schemas | Configuration is validated before entering processing. A creative-session snapshot is not a process, kernel, open-file or device-state checkpoint |
| **3 — Pulse DSP** | Seeded generation, event planning, offline buffer routing, effect processing and mastering | `src/generator.*`, `src/stochastic_router.*`, `src/audio_suite.*`, `src/quantum_audio.*`, `src/mastering.*` | Processing remains offline and bounded. Built-in processors are not VST/AU hosting, a real-time callback engine or a physical audio-device backend |
| **4 — Iron Probe** | Signal evidence, diagnostics, quality checks and operational measurements | `src/audio_evidence.*`, `src/audio_diagnostics.*`, `src/audio_telemetry.*`, project-quality checks and native evidence tests | Observation and reporting must not silently alter rendered samples, render parameters or processing order. Metrics state their method, units and limits |
| **5 — Flow Weave** | User-facing controls and workflow orchestration over published core contracts | Optional `VentuSample` Qt 6 Widgets target; `src/mainwindow.*`, focused dialogs and the local Playback Deck | UI code consumes core behavior; it does not own DSP semantics or file-format truth. Qt Multimedia remains desktop-only and must not enter portable DSP targets |

This mapping describes responsibility and intended dependency direction, not a claim that every responsibility is already isolated into a separate target. In particular, `ventusample_core` remains an aggregate compatibility target and the broader core decomposition is incremental. Any further split must identify the shared contract first and retain independently testable behavior.

### Dependency and boundary rules

1. **Dependencies point inward.** An outer circle may consume a lower-circle public contract. A lower circle must not depend on Qt presentation or an outer application workflow. The CMake target graph must remain acyclic.
2. **Keep I/O at explicit edges.** DSP kernels operate on bounded in-memory values and buffers. Filesystem access, serialization, import/export and peer integration are visible at their owning adapters or application boundary.
3. **Validate once at trust boundaries, preserve internal invariants.** Validate untrusted file metadata, paths, sample rates, channel counts, frame counts, buffer capacity, parameter ranges and serialized versions before core processing. Internal code may assert documented invariants without repeating unrelated parsing.
4. **Make effects visible.** APIs that read/write files, persist state, allocate owned resources, or invoke an external adapter must make that responsibility clear in their signature, name, type or explicit documentation. Do not add decorative naming schemes or rename established public symbols for aesthetics.
5. **Preserve deterministic render identity.** A render is governed by the explicit seed, profile, parameters, variation index and algorithm version described by ADR-0002. A change to output ordering, floating-point behavior, sample timing, format bytes or metadata requires a regression fixture and a compatibility decision. Cross-platform byte identity is claimed only where it is actually verified.
6. **Remove only confirmed waste.** Delete unreachable code, unused imports and abandoned stubs only after checking callers, build ownership, generated sources, compatibility shims and tests. Do not remove a declared migration boundary or historical compatibility surface merely because it is not part of the preferred path.
7. **Explain invariants, not syntax.** Comments state the reason for a bound, ordering, fallback prohibition, compatibility behavior or numeric choice. Prefer cohesive names and direct control flow; do not impose `forge_`, `bind_` or other ritual prefixes on existing language APIs.
8. **Keep observation separate from execution.** Evidence and diagnostics report what was measured; they do not rewrite samples or silently repair a render. A corrective operation must be an explicit processing step with its own contract and tests.

### Language and build contract

- Keep the current C++20 product core and the bounded C11 compatibility DSP target as declared in `AGENTS.md`, `project-contract.json` and `CMakeLists.txt`.
- Continue the repository's incremental Reaper/Pytyliki migration policy. Do not rewrite or remove the C++20 DSP implementation until a Pytyliki replacement passes numerical, audio and output-parity gates.
- CMake remains the single source of truth for targets, compiler features, build options and CTest registration. Do not add a parallel GNU Make build system.
- GCC, Clang and MSVC support must follow the actual CI/build matrix; do not promise untested architectures or compiler extensions.
- The supplied SAMBU compiler/linter/verifier is not present as an executable toolchain in this repository. Do not describe it as implemented. A future tool with that name would require a real specification, implementation, versioning, tests and CI integration before it can gate merges.

### Verification contract

Changes to a circle or dependency edge require proportionate evidence:

- **Circle 0:** bounded-buffer, malformed-input, numeric-limit and deterministic kernel tests; sanitizers where supported.
- **Circle 1:** malformed/truncated WAV and manifest tests, file-size/frame limits, schema validation, path safety and round-trip compatibility.
- **Circle 2:** parameter boundary tests, preset/session validation, seed/version reproducibility and backward-compatible serialized fixtures.
- **Circle 3:** seeded golden fixtures, effect-chain failure/rollback tests, clipping/peak bounds, channel/timing checks and audio-quality measurements with explicit methods and tolerances.
- **Circle 4:** measurement correctness, diagnostic determinism and proof that observation does not mutate the render.
- **Circle 5:** UI contract/accessibility tests where applicable, worker-thread lifecycle checks and a separate Qt-enabled build/test result. A core-only build is not evidence that the desktop target built.

Use the existing CTest targets, Python verification tools and CI workflows. Do not impose a blanket 100% public-API coverage claim unless coverage instrumentation, a defined denominator and enforceable evidence are added. A check is valid only for the exact revision, configuration, platform and inputs actually tested.

## Explicit non-goals

This decision does not authorize or imply implementation of:
- an operating-system kernel, secure boot, interrupt controller, custom allocator or hardware-abstraction layer;
- TCP/IP sockets, TLS service, cloud transport, network telemetry or background synchronization;
- AES data-at-rest services or boot/module signing as product features;
- an in-process real-time DSP callback, device drivers, hardware-level physical I/O, DAW transport, VST/AU hosting or live capture; local file playback is separately scoped in ADR-0005;
- a C17-only migration, a replacement Makefile, a speculative directory restructuring or an unimplemented SAMBU toolchain.

Any future expansion of product scope requires its own requirements, security review, architecture decision, implementation evidence and updated project contract.

## Consequences

The useful discipline of the supplied manifesto is preserved without changing VentuSample's identity. Contributors gain a six-layer ownership model and concrete tests for dependency direction, side effects, determinism and boundary safety. Existing paths, APIs, formats and language boundaries remain stable while decomposition proceeds through focused, reviewable changes.

## Adoption and supersession

This ADR was accepted when PR #312 merged into `main` at commit `fc862e39947519e98f6b2f0004860be5d2a7cd66` on 2026-12-05. It complements ADR-0001 and ADR-0002; it does not supersede their core/Qt or deterministic-render decisions. A later change that alters language, product scope, file formats, runtime behavior or dependency ownership must record explicit compatibility and migration gates here or in a superseding ADR.
