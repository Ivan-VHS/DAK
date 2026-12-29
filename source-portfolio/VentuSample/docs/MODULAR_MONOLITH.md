# Modular Monolith Architecture — VentuSample

**Status:** Proposed integration baseline  
**Scope:** VentuSample sample generation, music production, DSP, routing and rendering  
**Relationship:** Complements `ARCHITECTURE.md`, `project-contract.json` and the audio quality contracts. VentuSample remains the ecosystem's sole owner of audio/DSP.

## Target shape

VentuSample is one cohesive audio product around one versioned CrateGraph. The offline render path is the canonical reproducible engine; realtime preview is a constrained execution lane over shared DSP primitives. Workstation, playback, CLI, generators and exporters are adapters over the same project and engine contracts.

```text
Crate / Sources → Chop → Pocket → Sound Design
                → Arrangement → Route Graph
                → Mix → Offline Print + Session Receipt
```

This is one audio engine with cohesive internal modules, not a set of competing mini-workstations or standalone DSP implementations.

## Canonical module ownership

| Module | Owns | Must not own |
|---|---|---|
| Crate / CrateGraph | Session state, source fingerprints, graph, presets, seed and history | Duplicate project formats without migration |
| Chop Desk | Non-destructive slicing, transient marks and playback mapping | Destructive source rewriting |
| Pocket Engine | Musical time, groove, swing and bounded variation | UI timing or hidden random seeds |
| Tone Lab | Oscillators, envelopes, filters, saturation and modulation | Host/device lifecycle |
| Route Graph | Explicit buses/effects, cycle validation and latency analysis | Unbounded graph execution |
| Render Engine | Deterministic offline processing and export | UI-thread scheduling |
| Realtime Lane | Bounded callback processing and safe block-boundary updates | Allocation, blocking locks, file/network I/O or UI waits |
| Meter Room | Peak, RMS, loudness, crest and phase diagnostics | Unsupported mastering claims |
| Workstation / CLI / Playback Deck | Editing, local preview, batch generation and review | Alternative DSP or session authorities |
| Session Receipt | Graph, source hashes, seeds, parameters, versions and output hashes | Incomplete provenance |

## Monolith rules

1. There is one canonical DSP implementation per operation, linked into the core engine and reused by offline and realtime paths where semantics permit.
2. Offline rendering is deterministic from the CrateGraph, source hashes, seeds, plugin versions and render settings. Golden fixtures distinguish exact paths from floating-point tolerances.
3. Realtime processing has explicit callback budgets. It performs no allocation, filesystem/network I/O, blocking lock or UI wait; control changes cross bounded queues and apply at safe block boundaries.
4. Preview may approximate final print but must label the distinction. UI playback of local files is not proof of the realtime engine or device abstraction.
5. Project, graph, preset and export schemas are versioned. Migration is explicit, reversible where possible and covered by fixtures.
6. All desktop, CLI, generator and export surfaces use the same engine and session services. No mini-app may grow a second project database or DSP stack.
7. Audio/DSP modules belong here and nowhere else in the repository ecosystem. Reaper may provide language integration; it does not own a second audio engine.
8. One aggregate build/test gate covers core DSP, graph validation, determinism, realtime constraints, host/UI adapters, packaging and project migration.

## Migration gates

- **Inventory:** map every DSP implementation, session format, graph node, preset, plugin adapter, render entry point and UI caller.
- **Canonicalize:** merge duplicate primitives into the engine core only after numerical behavior and compatibility are verified.
- **Integrate:** route all surfaces through CrateGraph and shared engine services; preserve explicit offline/realtime boundaries.
- **Prove:** run golden renders, seed repeatability, malformed-graph tests, latency/cycle checks, realtime allocation checks and project round-trip fixtures.
- **Release:** publish one VentuSample release with session schema, engine revision, plugin versions, deterministic render settings and quality evidence.

Do not claim live device, plugin-host or driver support unless the corresponding adapter is implemented and tested.
