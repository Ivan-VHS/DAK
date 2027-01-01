# VentuSample — Ecosystem Boundary Contract

**Status:** architectural boundary policy, 2026-12-16. This document defines domain ownership and integration rules; it does not claim that every optional adapter is implemented.

## Product responsibility

VentuSample is the sole owner of audio production, sample generation, music analysis, DSP, musical time, routing, rendering, and audio-specific project data across the Ivan-VHS ecosystem.

## VentuSample owns

- Audio source ingestion, slicing/chopping, sample mapping, synthesis, sampler voices, effects, modulation, and DSP.
- Musical time, groove, swing, pattern generation, arrangement, and audio-session state.
- Audio routing graphs, latency/cycle validation, meters, loudness/phase analysis, and export.
- Deterministic offline rendering, seeds, presets, source fingerprints, and render receipts.
- Audio-specific plugin, device, and workstation workflows.

## VentuSample does not own

- General operating-system services, kernel drivers, or desktop session policy — DAK owns those.
- General-purpose language/compiler semantics — Reaper owns those.
- Generic processor benchmarking — Pytyliki owns those.
- Driver-package inventory and controlled device lifecycle operations — OPlague owns those.
- Repository merge eligibility or cross-project release orchestration — SAM owns those.

No other repository should grow a parallel audio engine, DSP module collection, sample generator, audio workstation, or audio plugin host. Cross-project audio functionality belongs in VentuSample and is exposed through explicit contracts.

## Approved integration boundaries

| Peer | Permitted exchange | Ownership rule |
|---|---|---|
| DAK | Audio-device enumeration, permissions, timing and native device interfaces | DAK owns platform/device access; VentuSample owns audio processing |
| Reaper | Versioned language bindings or build/toolchain support | Reaper owns language semantics; VentuSample owns audio-domain behavior |
| Pytyliki | Optional host-performance evidence for diagnostics | Measurement does not replace audio callback or real-time validation |
| OPlague | Device/package evidence for supported audio hardware | Device inspection does not become an audio compatibility guarantee |
| MEMENTO | Optional links to projects, tasks, and reminders | MEMENTO owns task/memo/alert records; VentuSample owns session state |

These are architectural exchange points, not claims that all adapters are available.

## Audio-specific invariants

1. Real-time audio callbacks must not allocate, block on unbounded operations, or perform file/network I/O.
2. Audio processing and offline rendering use explicit sample-rate, channel-layout, buffer-size, and latency contracts.
3. Deterministic rendering records its seed, parameters, source fingerprints, and engine version.
4. Plugin and routing interfaces are versioned; unsupported plugins or graph cycles fail with actionable diagnostics.
5. Audio assets and user projects remain owned by VentuSample; other projects link to stable exported artifacts rather than copying session state.

## Cross-repository change gates

A shared feature must be reviewed by the audio-domain owner, specify real-time versus offline behavior, identify the owning schema/API, include deterministic and regression tests where applicable, and prove that non-audio consumers do not gain hidden DSP dependencies.

## Change acceptance

A cross-project change is ready only when VentuSample remains the unique audio-domain source of truth, the integration contract is versioned, real-time safety is tested, rendering evidence is reproducible, and no parallel audio implementation is introduced elsewhere.
