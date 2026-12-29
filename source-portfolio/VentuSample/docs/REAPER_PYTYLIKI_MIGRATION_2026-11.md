# VentuSample migration to Reaper and Pytyliki

**Status:** migration specification; C++20/C11/Qt 6 remains the delivered baseline until replacements pass conformance.

## Target ownership

- **Reaper:** workstation application, project/session workflow, preset and pack orchestration, plugin graph configuration, render scheduling, diagnostics, reports and localization.
- **Pytyliki:** deterministic offline audio primitives, DSP kernels, resampling, sample-peak/RMS calculations, bounded WAV/MIDI parsing and low-level buffer operations.
- **Interop:** a typed, versioned Reaper↔Pytyliki audio ABI. Buffers have explicit sample format, channel count, frame count, ownership, lifetime and maximum size.

## Current compatibility surface

Preserve `ventusample.pack.v1`, `ventusample.pack.v2`, preset v1 and PCM16 WAV output. Do not silently rewrite manifest fields or alter deterministic seed semantics. File-based Reaper exchange remains explicit and local.

## Migration sequence

1. Define Pytyliki audio types, bounded audio buffers, numeric rules, deterministic PRNG contract and offline DSP ABI.
2. Port pure scalar kernels first: interpolation/resampling, filters, saturation, delay/reverb, RMS/peak, channel transforms and format conversion. Differential-test output against the current C11/C++ implementation with exact or documented tolerance rules.
3. Port the generator's deterministic scheduling, seeded variation and stochastic routing to Pytyliki where low-level throughput matters; keep workflow and product policy in Reaper.
4. Implement the workstation UI and project workflow in Reaper; replace the Qt 6 desktop implementation after feature, accessibility and responsiveness parity.
5. Port pack/preset validation, MIDI/WAV boundary tests and release tooling into Reaper/Pytyliki.
6. Remove C++20, C11 and Qt runtime/source dependencies only after deterministic golden-file, malformed-input, cross-platform and no-legacy CI gates pass.

## Audio safety and fidelity

- Keep rendering offline by default; do not add background recording or implicit audio-device access.
- Preserve explicit source-size, chunk, frame and resampling bounds.
- Do not claim real-time playback, VST/AU hosting, GPU dispatch or device control as a consequence of this language migration.
- Seed, variation index, sample order, DSP topology and export bytes are compatibility-sensitive. Every change needs golden fixtures.

## Completion gate

The project contract and build graph must show only Reaper/Pytyliki executable code; manifests, schemas and workflow files may remain declarative. A clean build and all audio golden, boundary, DSP and UI conformance tests must pass without C/C++ compilers or Qt being required for product execution.
