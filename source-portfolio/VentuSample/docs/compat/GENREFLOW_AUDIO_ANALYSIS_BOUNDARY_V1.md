# GENREFLOW optional audio-analysis boundary v1

**Owner:** Pytyliki C11 audio-analysis companion  
**Upstream musical semantics:** Reaper / GENREFLOW  
**Offline MIDI and DSP owner:** VentuSample  
**Execution model:** caller-driven, synchronous, read-only analysis

## 1. Ownership

GENREFLOW genre definitions, composition semantics, source parsing, musical
event generation and compiler policy belong to Reaper. VentuSample owns
Standard MIDI File import and offline audio/DSP processing. Pytyliki does not
own another genre compiler, a MIDI parser, a synthesis engine, an effect rack
or a realtime audio host.

The previous Pytyliki DSP module migration remains authoritative: VentuSample
owns the migrated processing modules. Do not copy those sources back into
Pytyliki as part of GENREFLOW integration.

## 2. Optional analysis API

Pytyliki exposes a separate C11 companion library through
`src/compat/pytyliki-dsp/audio_dsp.h`:

- ABI version: `PYTYLIKI_AUDIO_DSP_ABI_VERSION == 1`
- Function: `pytyliki_audio_analyze_v1`
- Input: caller-owned, interleaved mono/stereo float view
- Sample rate: 8,000..192,000 Hz
- Frame ceiling: 20,000,000
- Processing: synchronous, read-only and allocation-free
- Pointer lifetime: no sample pointer is retained after return

Its report includes peak, RMS, crest factor, per-channel RMS and DC offset,
Mid/Side RMS, a validity-qualified stereo correlation value, descriptive
low/mid/high band RMS estimates, and the count of samples at or above
full-scale magnitude.

This analyzer does not decode MIDI, render audio, mutate or normalize samples,
clip, repair, open audio devices, schedule playback, read or write files,
retain caller memory, or upload data. The band estimates are not phase-linear
crossovers. The report is not LUFS/EBU loudness or a true-peak measurement.

## 3. Optional data path

1. Reaper compiles a GENREFLOW composition to Standard MIDI File.
2. VentuSample parses the MIDI under its existing bounds and performs any
   explicitly requested offline rendering or processing.
3. A caller that already owns a rendered float buffer may pass that buffer to
   `pytyliki_audio_analyze_v1` for read-only measurements.
4. The caller decides whether and how to use the analysis report. Pytyliki
   neither changes the render nor feeds automatic modifications back into
   VentuSample.

This is an API-level integration boundary, not a runtime dependency or a
cross-process shared-memory promise. The audio buffer must already be
materialized and its actual allocation must contain at least
`frames * channels` readable float samples.

## 4. Verification and maturity

The C11 analysis API has its own CMake target and focused CTests. The additional
`tests/compat/test_genreflow_audio_boundary.c` consumer test passes a synthetic
rendered stereo PCM buffer through the existing ABI, checks stable metrics and
byte-for-byte input immutability, then proves a NaN input leaves the output
report untouched. GENREFLOW integration does not change that ABI or add a
dependency on Reaper or VentuSample to the Pytyliki workstation.

No GENREFLOW MIDI reader, synthesis backend, WAV/FLAC file adapter, audio
device access, effect processor, realtime callback or automatic genre
classifier is implemented in this repository by this boundary document.
Those capabilities must be implemented and tested by their owning project
before being described as available.
