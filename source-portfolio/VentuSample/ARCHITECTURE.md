# VentuSample — System Core

**VentuSample** is the ecosystem's sole owner of audio production, sample generation, music analysis, DSP, routing and rendering. **VentuSample Workstation** is the project centre. A production session is one versioned **CrateGraph**.

## One production graph

```text
Source → Chop → Pocket → Sound Design → Arrangement → Mix → Print
```

## Compact audio model

| Core part | Responsibility |
|---|---|
| **Crate** | Project sources, metadata, presets, seed, graph and history. |
| **Chop Desk** | Non-destructive slicing, transient marks, pitch/playback mapping. |
| **Pocket Engine** | Musical time, groove, swing and rhythmic variation. |
| **Tone Lab** | Sampler voices, synthesis, filters, saturation and modulation. |
| **Route Graph** | Explicit buses/effects with cycle and latency checks. |
| **Print Engine** | Deterministic offline rendering and export. |
| **Meter Room** | Peak, RMS, loudness, crest and phase diagnostics. |
| **Session Receipt** | Source fingerprints, graph, seed, versions, parameters and output hashes. |

These are cohesive modules inside one audio engine—not standalone competing applications.

## Procedural synthesis core

The reusable offline synthesis primitives live in `src/procedural_synthesis.*` and are linked into `ventusample_core`:

- `AudioFormat` and non-owning interleaved `AudioBlock` validate bounded sample dimensions; block gain and clear operations work in caller-owned memory.
- `PolyBlepOscillator` provides sine, PolyBLEP saw/square, triangle and seeded white-noise waveforms.
- `AdsrEnvelope` uses explicit sample-counted Attack, Decay, Sustain and Release transitions.
- `renderKick` writes a seeded mono kick into caller-owned memory, with parameter checks and a ten-second render bound.

These operations do not allocate during sample/block processing. Buffer ownership and file output remain in the offline render/orchestration layer. This module is not a live device callback, VST/AU host or driver.

## Offline rendering and desktop playback

**Offline lane:** canonical reproducibility. Output is determined by project graph, source hashes, seed, plug-in versions and render settings. Golden fixtures distinguish exact integer/fixed-point paths from floating-point tolerances.

**Realtime lane:** hard real-time callback. No allocation, blocking locks, filesystem/network I/O or waits for UI work. Control changes cross bounded queues and apply at safe block boundaries. Preview may approximate but is visibly distinct from final print.

### Playback Deck — local preview lane

The Qt desktop Playback Deck uses QMediaPlayer and QAudioOutput to play user-selected local files through the system audio backend. It provides a bounded queue, play/pause/stop/previous/next, seeking, volume/mute, playback speed, output selection, shuffle/repeat, local M3U playlists and drag-and-drop. PCM16 WAV files accepted by the existing bounded C11 reader receive an asynchronous min/max waveform preview.

This is a file-listening and sample-audition surface. It does not feed the offline renderer, implement a multitrack arrangement timeline, record live input, host VST/AU plugins, fetch remote media or install/control audio drivers. Codec support follows the installed Qt Multimedia platform backend.

### Future DSP callback boundary

An in-process real-time DSP callback is not provided by the Playback Deck. Any future callback must have a separate implementation and verification gate; it must not allocate memory, block on locks, perform filesystem/network I/O or wait for UI work.

Workstation groups project/crate management, chopping, pocket, tone, routing, meters and print queue around one session graph. Reaper may provide scripting/expressions, but does not own audio buffers or callbacks. Pytyliki may provide validated processor profiles, never output semantics. DAK may provide platform audio services; VentuSample keeps the portable engine and host adapters. No competing audio/DSP engine belongs elsewhere in the ecosystem.

- **VentuSample owns all audio/DSP modules** across the ecosystem. DSP, sample generators, music-style models, mastering, audio diagnostics and local sample-audition UX belong here rather than in Pytyliki, Reaper or OPlague.
- **Reaper** may provide a scripting/expression interface and compile automation; it does not own audio buffers or the audio callback.
- **Pytyliki** may provide a validated processor profile for selecting safe render strategies. A benchmark score never changes audio output semantics automatically.
- Qt Multimedia selects an available system audio output for local playback. VentuSample does not implement, install or configure audio drivers.

Connect one chop→pocket→print path through the shared engine; emit a Session Receipt and reproduce it in CI. Verify callback allocation/lock constraints, queue overflow, graph cycles, channel layouts and latency accounting.

- Same Crate inputs reproduce the offline render within declared numeric tolerance.
- Realtime callbacks remain bounded and non-blocking.
- Ordinary editing never destructively rewrites source media.
- Musical time supports tempo and meter maps, not one forced BPM.
- Audio/DSP ownership stays in VentuSample.


## Modular-monolith realization contract

VentuSample is one offline audio-production product with one authoritative CrateGraph and one shared audio engine. Crate, Chop Desk, Pocket Engine, Tone Lab, Route Graph, Print Engine and Meter Room are cohesive modules in that engine—not separate applications that reimplement session or DSP semantics.

- Keep session state, graph evaluation, audio formats, DSP primitives and render semantics canonical in the shared core.
- Workstation UI, CLI, preview playback, file-format adapters and optional companion tools consume the same session and engine contracts; they do not maintain competing audio graphs.
- Preserve the offline-first production path. Real-time callback boundaries remain bounded and non-blocking; general control-plane I/O, project persistence and UI work stay outside the callback.
- Use the existing root CMake graph as the single native composition point. Build the core once, then attach desktop and platform adapters without compiling a second DSP implementation.
- Retire duplicate algorithms only after deterministic audio fixtures, render-hash comparisons, graph/latency tests and project-format compatibility checks pass.

A monolithization change is complete only when a saved CrateGraph renders consistently through the supported print and preview paths, with stable output and no parallel audio-domain authority.
