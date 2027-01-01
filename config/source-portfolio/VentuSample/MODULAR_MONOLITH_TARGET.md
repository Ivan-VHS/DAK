# VentuSample — Unified Modular Monolith Target

**Status:** architecture migration proposal, v1  
**Baseline:** current `ARCHITECTURE.md`, CrateGraph and procedural synthesis core  
**Product boundary:** the ecosystem's only owner of audio, DSP, sample generation, music analysis and rendering.

## Target shape

One audio engine and one canonical session graph drive every production surface:

```text
CLI / Workstation / Preview Deck
              |
       Session Facade
              |
       CrateGraph Model
              |
 Import → Chop → Pocket → Tone → Arrange
              → Route Graph → Meter → Print
              |
      Audio Engine + DSP Core
         |              |
 Offline Render     Realtime Adapter
         |              |
    Session Receipt / Output
```

The offline and realtime paths share domain models and DSP primitives where safe, but retain separate execution policies. The realtime path must never inherit blocking or allocation behavior from offline orchestration.

## Module ownership

- **Crate:** sources, metadata, presets, seed, graph and history.
- **Chop Desk:** non-destructive slicing and sample mapping.
- **Pocket Engine:** tempo, meter, groove and swing.
- **Tone Lab:** sampler voices, synthesis, filters and modulation.
- **Arrangement:** musical structure and clip placement.
- **Route Graph:** buses/effects, cycle detection and latency accounting.
- **Meter Room:** peak, RMS, loudness, crest and phase analysis.
- **Print Engine:** deterministic offline rendering and export.
- **Playback Deck:** local preview only; not a second production engine.
- **Session Receipt:** inputs, graph, seed, versions, parameters and output hashes.

## Monolithization rules

1. One canonical CrateGraph and one session facade.
2. All UI, CLI and automation entry points use the same graph and application services.
3. One authoritative DSP implementation; remove duplicate DSP only after numerical parity tests.
4. Offline rendering owns file I/O and orchestration; sample/block processing uses caller-owned bounded buffers.
5. Realtime callbacks perform no allocation, blocking lock, file/network I/O or UI wait.
6. Changes cross bounded queues and apply at safe block boundaries.
7. Every print records reproducibility inputs and numeric tolerance.
8. All audio/DSP modules remain in VentuSample; other repositories may integrate via explicit contracts but must not copy the engine.

## Repository consolidation sequence

1. Map existing audio modules and frontends to the owners above.
2. Consolidate session loading, graph validation and command handling behind one facade.
3. Link desktop, CLI and preview surfaces against the same audio core.
4. Unify sample-format, channel-layout, tempo/meter and error contracts.
5. Connect one chop → pocket → tone → route → print path with a verifiable receipt.
6. Split offline and realtime adapters explicitly, then retire duplicate code after regression and performance tests.

## Acceptance gates

- Same Crate inputs reproduce offline output within declared tolerance.
- Graph cycles, invalid channel layouts and latency inconsistencies are rejected.
- Realtime callback tests verify zero allocation and bounded work.
- Preview remains local-file playback, distinct from the production timeline.
- Golden fixtures cover oscillators, envelopes, slicing, routing and render output.

## Safety of migration

Do not collapse realtime and offline execution into one unrestricted code path. Do not add network playback, remote media, or driver installation as part of architectural consolidation.
