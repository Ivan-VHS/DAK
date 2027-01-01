# VentuSample — Modular Monolith Contract

**Status:** target architecture and migration gate; not a claim that every item is already implemented.

## Product boundary

VentuSample is the ecosystem's sole owner of audio production, sample generation, music analysis, DSP, routing and rendering. The DAW Workstation and sample-generation workflows are surfaces over one canonical project/session graph and one audio engine.

## Canonical modules

1. **CrateGraph** — project, sources, metadata, seeds, presets, graph and history.
2. **Source and Chop** — bounded import, non-destructive slicing and playback mapping.
3. **Pocket** — musical time, groove, swing and deterministic variation.
4. **Tone Engine** — sampler voices, synthesis, filters, saturation and modulation.
5. **Route Graph** — buses, effects, cycle detection, latency and automation.
6. **Realtime Engine** — device callback and bounded control queues.
7. **Print Engine** — deterministic offline render and export.
8. **Meter and Receipt** — measurements, provenance, parameters and output hashes.
9. **Workbench Adapters** — desktop, CLI, import/export and optional plug-in host.

## Monolith rules

- Keep one authoritative audio graph, engine and session model; do not build separate generators or DSP stacks for each UI.
- Keep offline rendering deterministic and separate from realtime playback/recording.
- The realtime callback performs no allocation, blocking lock, filesystem/network I/O or UI wait.
- Plug-in hosting remains an explicit extension boundary; it must not fork the native engine's routing or session semantics.
- All audio/DSP code remains in VentuSample. Other repositories may consume versioned metadata or control APIs, not duplicate DSP.
- Reaper may provide scripting/expressions but does not own audio buffers or callbacks.
- Preserve offline project creation and rendering where supported; external devices are optional adapters.

## Build and verification gate

Build the portable engine once and link all supported desktop/CLI surfaces to it. Required checks: graph validation, deterministic render fixtures, sample-format bounds, routing-cycle and latency tests, real-time callback allocation/lock checks, device-adapter tests and one end-to-end create→arrange→mix→print path. Mark optional SDK/plug-in features explicitly.

## Migration sequence

1. Inventory engine, DAW, generator, UI, device, plug-in and export paths.
2. Identify duplicated audio/session models and choose the canonical graph.
3. Route generators, preview and workstation operations through the same engine API.
4. Separate realtime and offline execution contracts without duplicating DSP semantics.
5. Remove obsolete paths only after golden renders, project compatibility and callback evidence pass.

## Acceptance invariants

- One CrateGraph and one audio/DSP owner.
- Offline output is reproducible within its declared numeric model.
- Realtime code respects hard callback constraints.
- UI and device adapters cannot redefine audio semantics.
- Plug-in and SDK optionality does not fragment the core product.
