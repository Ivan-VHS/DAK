# Offline audio DSP analysis core v1

**Status:** first deterministic analysis slice. This document describes the delivered C11 API in this branch; it does not describe an audio effect rack or a real-time engine.

## Purpose

The audio ecosystem needs one consistent, read-only description of a rendered buffer before processors make decisions. The first slice supplies a bounded analysis primitive that later Reaper-owned graph policy and Pytyliki-owned sample kernels can share.

The API is deliberately separate from the existing processor-workstation core and does not change processor discovery, benchmark reporting, hardware access or the existing general-purpose C ABI.

## C11 contract

Header: `src/compat/pytyliki-dsp/audio_dsp.h`  
Function: `pytyliki_audio_analyze_v1`  
Library target: `ventusample_pytyliki_dsp`

Input is a caller-owned, interleaved mono/stereo `float` view. Supported sample rates are 8,000–192,000 Hz and the upper frame bound is 20,000,000. The function is synchronous, read-only, allocation-free and does not retain pointers after return.

The analysis report contains:

- sample peak, RMS and crest factor;
- left/right RMS and per-channel DC offset;
- Mid/Side RMS;
- stereo correlation, with an explicit validity flag for silence and mono;
- descriptive low/mid/high band RMS estimates;
- the count of samples whose absolute value is at least 1.0.

Band estimates use first-order analysis splits around 160 Hz and 5 kHz; the upper split is capped below Nyquist. They are not phase-linear crossover outputs. The report is not an LUFS/EBU loudness measurement, a true-peak meter or a phase-repair command.

## Failure and mutation behavior

Malformed shapes, unsupported rates, an empty buffer or any NaN/Inf sample return `PYTYLIKI_AUDIO_DSP_INVALID_ARGUMENT`. The caller's input and output structures remain unchanged on failure. Finite samples above full scale are measurable; the analyzer does not clip, normalize or repair them.

The API cannot validate the actual allocation length behind a raw C pointer. Callers must ensure that the supplied memory contains at least `frames * channels` readable float samples.

## Build and verification

The standalone target is built with the rest of the CMake project. Its focused CTest is `offline-audio-analysis-v1-tests`. The target is not linked into the existing workstation executable or `pytyliki_ffi`; consumers opt into the companion static library explicitly.

## Next stages — not implemented by this slice

1. Numeric reference fixtures for filters, gain stages, saturation and oversampling.
2. A bounded buffer-processing ABI with explicit ownership, format, channel layout and error mapping.
3. Reaper-owned typed processing graph, macro mapping, ordering, sidechain control edges and state serialization.
4. Core processors and methods introduced one independently tested algorithm at a time.
5. Optional SIMD dispatch only after scalar reference behavior, runtime CPU-feature detection and reproducible benchmarks exist.

Do not infer AVX-512 support, zero-copy cross-process behavior, look-ahead latency, LUFS compliance, AI reconstruction or real-time safety from this analysis API.
