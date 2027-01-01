# Procedural Instrument Engine v1

VentuSample's procedural instrument engine adapts the physical-modelling and genetic-generation ideas from the supplied C# architecture note to the repository's native C++20 offline-rendering contract.

## What is implemented

- A bounded, pre-prepared polyphonic voice pool (1–64 voices) with fixed-capacity delay lines.
- Four deterministic synthesis archetypes: Karplus–Strong-style living string, inharmonic modal body, hybrid waveguide/modal, and a PolyBLEP-corrected virtual-analogue saw.
- Velocity-sensitive excitation, short attack noise, low-pass losses, dispersion, nonlinear feedback, body memory and slow deterministic pitch drift.
- A normalized instrument genome with deterministic mutation and crossover.
- MIDI-note rendering into VentuSample's existing stereo `AudioBuffer`, preserving MIDI note provenance for the current WAV/MIDI export path.
- An offline quality report with peak, RMS, DC offset, attack/sustain spectral-centroid estimates, stereo correlation and a deterministic heuristic fitness score.
- Bounds and finite-value validation for sample rate, frame count, polyphony, genome parameters and MIDI events.

## Use

```cpp
#include "procedural_instrument.hpp"

ventu::procedural::InstrumentEngine engine;
std::string error;
if (!engine.prepare({48000u, 48000u * 8u, 24u}, error)) {
    // Surface error in the caller's UI/logging context.
}

ventu::procedural::InstrumentGenome genome;
genome.seed = 0x12345678u;
genome.archetype = ventu::procedural::Archetype::HybridWaveguide;
const auto result = engine.render(genome, midiNotes, frameCount);
if (result) {
    // result.audio is a normal VentuSample stereo AudioBuffer.
    // Pass it to ventu::writeWave(), ventu::measure(), or the pack workflow.
}
```

Call `prepare()` outside any latency-sensitive processing path. It allocates the voice pool once; the per-sample synthesis loop uses pre-existing voice state and fixed arrays. `render()` is still an offline API and allocates its returned `AudioBuffer`; it is not advertised as a no-allocation live callback.

## Explicit product boundary

This module does not implement a VST3 ABI, plugin scanner, DAW host, audio-device lifecycle, live recording, lock-free graph replacement, cloud inference or an AI perceptual model. Fitness is a transparent heuristic measurement, not an AI critic. A real-time plug-in target requires a separate host/format integration and callback-specific verification before it can be advertised as available.

## Build and test

The module is compiled into `ventusample_core`. Its contract tests are registered as `ventusample-procedural-instrument` in CTest. The normal portable-core build remains Qt-independent.
