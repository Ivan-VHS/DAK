# VentuSample mathematical and DSP specifications

The mathematical layer documents the numeric and signal-processing contracts of the offline renderer. It must remain tied to the actual scalar implementation and deterministic fixtures.

## Canonical sources

- [Architecture and audio contract](../docs/ARCHITECTURE.md) — render stages, ownership and numeric limits.
- [Offline mastering](../docs/MASTERING.md) — linked stereo dynamics and peak handling.
- [MIDI and resampling](../docs/MIDI_AND_RESAMPLING.md) — timing and conversion boundaries.
- [Quantum Audio Engine](../docs/QUANTUM_AUDIO_ENGINE.md) — reusable offline DSP kernels.
- [Sound Truth Duties v1](../docs/SOUND_TRUTH_DUTIES_V1.md) — named C11 DSP duties and Reaper control contract.

## Selective formula traceability

Use `@math-ref MATH-VENTU-<DOMAIN>-<NNN>` for non-trivial numeric algorithms, resampling, filter behavior, dynamics, stereo transforms and deterministic routing. Each record states sample rate, channel/buffer assumptions, units, precision, clipping/denormal behavior, bounds, implementation owner and regression fixtures. UI code and parameter forwarding do not require theorem references.

For any deterministic rendering path, the output is a function of the explicitly declared seed, profile, parameter set, variation index and algorithm version. A test should compare repeated renders and assert the documented sample/metadata invariants. If an algorithm changes, update fixture provenance and explain whether bit-identical or tolerance-based compatibility is expected.

For signal transforms, state the sample domain and channel semantics. Peak, RMS, correlation and resampling claims must match the actual implementation, including windowing/filter boundaries and numeric limits. Never label sample-peak checks as true-peak or LUFS certification unless the implementation and evidence support that exact claim.

## Verification boundary

The engine is an offline renderer. Deterministic property-style fixtures validate bounded inputs, repeatability, WAV round-trip, clipping and scalar/reference agreement. They do not imply real-time playback, VST/AU hosting, automatic key/BPM detection or mastering-standard certification.
