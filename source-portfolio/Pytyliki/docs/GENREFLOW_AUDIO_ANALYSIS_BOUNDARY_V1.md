# GENREFLOW audio ownership boundary v1

**Canonical language and composition semantics:** Reaper / GENREFLOW  
**Offline MIDI, sample processing and DSP:** VentuSample  
**Native systems mechanisms:** Pytyliki  
**Execution boundary:** explicit versioned contracts; no duplicate audio subsystem

## Ownership

Reaper owns GENREFLOW source semantics, parsing, composition policy and the
musical event model. VentuSample owns MIDI import/export, sample handling,
offline rendering, audio analysis, DSP and the corresponding regression
fixtures.

Pytyliki owns general native mechanisms such as processor discovery, memory,
ABI layout, bounded host operations and measurements. It does not own an
audio-analysis, audio-generation, WAV-processing, genre-fingerprint or
loudness subsystem.

Audio-specific implementation and test fixtures belong in
[VentuSample](https://github.com/Ivan-VHS/VentuSample). Do not copy, fork or
reintroduce those modules in Pytyliki through a GENREFLOW adapter.

## Integration rules

1. Reaper expresses musical intent and produces the versioned composition
   contract.
2. VentuSample validates and consumes that contract for offline MIDI/audio
   work under its own resource and provenance limits.
3. Pytyliki may provide a generic native primitive only when it has an
   independent systems use case, a stable public ABI and no audio-domain
   semantics.
4. Cross-project transfer uses an explicit versioned contract; it must not
   create a second DSP implementation or a hidden runtime dependency.
5. Render changes remain owned and tested in VentuSample. GENREFLOW source
   changes remain owned and tested in Reaper.

## Verification boundary

A parser, schema, generic buffer type or native benchmark does not establish
audio-format support, MIDI support, DSP capability, loudness compliance,
genre recognition or render correctness.

Those claims require the owning VentuSample tests and fixtures. This document
records repository ownership; it is not evidence that any unimplemented
adapter, device interface or real-time processing path exists.
