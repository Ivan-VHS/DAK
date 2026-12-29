# Product System

## Product identity and main application

**VentuSample** is the ecosystem's sole owner of audio production, sample generation, music analysis, DSP, routing and rendering. **VentuSample Workstation** is its single project centre.

## Complete audio stack

```text
VentuSample Workstation — projects, arrangement, sound design, export
  ├─ Crate Browser / Project Manager
  ├─ Chop Desk — slicing and sample mapping
  ├─ Pocket Editor — groove, timing and patterns
  ├─ Tone Lab — sampler, synthesis and modulation
  ├─ Route Graph — buses, effects and routing
  ├─ Meter Room — analysis and diagnostics
  ├─ Playback Deck — local file queue, transport, output selection and sample audition
  └─ Print Queue — deterministic render and export
Application services — sessions, presets, assets, undo/history and render
Audio frameworks — Qt Multimedia local playback adapter; sample clock, event scheduler, plugin and routing APIs
DSP core — voices, envelopes, filters, saturation, modulation and meters
Platform layer — audio devices, filesystem and desktop UI
Data layer — project graph, source fingerprints, presets and render receipts
Helper tools — batch renderer, pack validator, waveform inspector, converter
```

## Real-time and data rules

The Playback Deck is a desktop-only local file preview surface backed by Qt Multimedia and the user's selected system output. It does not route playback through the offline renderer or mutate generated assets. Offline rendering remains deterministic and independent. No live-input capture or in-process real-time DSP callback is claimed; any future callback must have its own non-blocking, allocation-free and bounded control contract. Receipts record offline render sources, graph state, seed, parameters, versions and output hashes.

## Visual and completion system

Use Ivan-VHS black / white / yellow as the product shell palette while preserving semantic waveform and spectral colors. Keep editing surfaces precise, dense and accessible. DSP features require numerical and boundary tests plus real-time safety review. Exports require independently verifiable receipts. No other repository may host a competing audio/DSP engine.

## Application access and writable projects

VentuSample Workstation is a **read/write application**. Users MUST be able to create, edit and save projects, arrangements, sample maps, patterns, instrument/effect presets, routing graphs and export/render jobs. Project state, undo/history and generated media are application-owned writable resources. Real-time audio callbacks remain free of filesystem/network I/O and blocking operations; project saving and asset management run on the control/UI side. A real-time safety boundary does not make the Workstation read-only.

Normative access rule: [Universal Application Access Policy v1](https://github.com/Ivan-VHS/DAK/blob/main/docs/APPLICATION_ACCESS_POLICY_V1.md) applies to this product and every application across the Ivan-VHS ecosystem. Every application must have meaningful writable application-owned state; `read-only` is operation-level only.