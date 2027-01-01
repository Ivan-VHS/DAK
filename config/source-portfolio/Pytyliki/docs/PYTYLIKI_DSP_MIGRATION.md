# Pytyliki audio ownership and migration boundary

**Status:** completed in the VentuSample repository  
**Current owner:** VentuSample  
**Pytyliki scope:** processor/ISA discovery, read-only hardware evidence, bounded measurements, memory utilities, metrics, QCS and the explicit native ABI.

## Ownership

VentuSample is the sole owner of creative audio generation, signal processing, sample analysis and audio diagnostics. The remaining Pytyliki C11 audio-analysis, genre-envelope and loudness-compatibility modules have been transferred to VentuSample under `src/compat/pytyliki-dsp/`.

The transfer includes their source, public headers, regression tests, CMake/CTest wiring, example program, documentation, v1 schema and the original Pytyliki MIT license notice. Historical `pytyliki_*` symbols and `pytyliki.audio-loudness.v1` are retained only as compatibility identifiers; they do not change repository ownership.

## Source of truth

- [VentuSample migration record](https://github.com/Ivan-VHS/VentuSample/blob/main/docs/PYTYLIKI_DSP_MIGRATION.md)
- [VentuSample compatibility source](https://github.com/Ivan-VHS/VentuSample/tree/main/src/compat/pytyliki-dsp)
- [VentuSample compatibility tests](https://github.com/Ivan-VHS/VentuSample/tree/main/tests/compat)
- [VentuSample retained v1 schema](https://github.com/Ivan-VHS/VentuSample/blob/main/schemas/pytyliki.audio-loudness.v1.schema.json)

## Boundary

Pytyliki must not reintroduce audio buffers, WAV processing, DSP, loudness measurement, genre-envelope analysis, synthesis, sample generation or audio-device functionality. Generic numeric/processor measurement primitives remain in Pytyliki only when they have no audio-domain ownership or dependency.

Changes to the migrated algorithms and their tests are made in VentuSample. Pytyliki may maintain this ownership record and versioned cross-repository metadata where required, but must not maintain a duplicate implementation.

The migration is offline and buffer-based. It does not imply a real-time audio driver, audio-device access or a plugin host.
