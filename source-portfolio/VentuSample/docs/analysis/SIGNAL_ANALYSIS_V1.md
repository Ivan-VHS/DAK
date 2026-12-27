# VentuSample signal-analysis core v1

**Status:** implemented source slice, with cross-platform CI qualification pending on the integration branch.

## Purpose

VentuSample owns the bounded, read-only signal-analysis primitive used to describe an already-rendered PCM buffer. This is not an effect rack, renderer or real-time audio engine.

## C11 contract

- Header: `src/analysis/signal_analysis_v1.h`
- Implementation: `src/analysis/signal_analysis_v1.c`
- Function: `ventusample_audio_analyze_v1`
- Library target: `ventusample_signal_analysis`
- ABI namespace: `ventusample_audio_*`

Input is a caller-owned, interleaved mono/stereo `float` view. Supported sample rates are 8,000–192,000 Hz and the frame bound is 20,000,000. The function is synchronous, read-only, allocation-free and does not retain sample pointers after return.

The report contains sample peak, RMS and crest factor; left/right RMS and per-channel DC offset; Mid/Side RMS; stereo correlation with a validity flag; descriptive low/mid/high band RMS estimates; and a count of samples at or above full-scale magnitude.

Band estimates use first-order analysis splits around 160 Hz and 5 kHz, with the upper split capped below Nyquist. They are descriptive measurements, not phase-linear crossovers, LUFS/EBU loudness, true-peak metering or phase repair.

## Failure and mutation behavior

Malformed shapes, unsupported rates, an empty buffer or NaN/Inf samples are rejected. The input and output structures remain unchanged on failure. Finite samples above full scale can be measured; the analyzer does not clip, normalize or repair them.

The API cannot validate the allocation length behind a raw C pointer. Callers must ensure that the supplied memory contains at least `frames * channels` readable float samples.

## Verification

Focused CTest targets cover the analysis API, read-only behavior, invalid input, stereo metrics and a standalone example. Exact-head CI remains the authoritative Windows/Linux build qualification.

## Next stages — not implemented by this slice

1. Numeric reference fixtures for filters, gain stages, saturation and oversampling.
2. A bounded buffer-processing ABI with explicit ownership, format, channel layout and error mapping.
3. Reaper-owned typed processing graph, macro mapping, ordering, sidechain control edges and state serialization.
4. Core processors and methods introduced one independently tested algorithm at a time.
5. Optional SIMD dispatch only after scalar reference behavior, runtime CPU-feature detection and reproducible benchmarks exist.

Do not infer AVX-512 support, zero-copy cross-process behavior, look-ahead latency, LUFS compliance, AI reconstruction or real-time safety from this analysis API.
