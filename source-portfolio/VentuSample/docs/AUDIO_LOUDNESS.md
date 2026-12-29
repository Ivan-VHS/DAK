# Integrated loudness measurement

**Implementation:** C++20 · offline · read-only · pack manifest v2  
**Algorithm:** ITU-R BS.1770-5 Annex 1, gated integrated loudness

## What it reports

VentuSample measures integrated loudness after generator processing, optional legacy sample-peak normalization and the optional offline mastering stage, immediately before PCM16 WAV quantization. The result is stored as `integrated_lufs` in each pack v2 file record. The manifest declares `loudness_standard: ITU-R BS.1770-5`.

The measurement applies K-weighting, calculates 400 ms blocks with 75% overlap, removes blocks at or below −70 LKFS, calculates absolute-gated loudness, then applies the relative gate 10 LU below that value. Mono and stereo channel weights are 1.0.

Reference filter coefficients are the ITU-R values for 48 kHz. For other sample rates, the implementation reconstructs the analog prototype through the inverse bilinear transform and maps it to the active rate. Analysis uses a bounded rolling block buffer and does not change source samples.

## Result contract

| Field | Meaning |
|---|---|
| `valid` | Input shape and samples passed validation |
| `integratedLufs` | Optional integrated loudness value in LUFS |
| `blockCount` | Number of complete 400 ms windows |
| `absoluteGatedBlockCount` | Windows above the −70 LKFS absolute gate |
| `relativeGateLufs` | Relative threshold derived from absolute-gated blocks |
| `relativeGatedBlockCount` | Windows retained after both gates |

A missing `integratedLufs` is intentional for audio shorter than 400 ms or for content that does not pass the absolute gate. A short transient is not assigned a fabricated LUFS value.

## Limits

- Accepted input is mono or stereo, 8–192 kHz, at most 20,000,000 frames.
- Multi-channel layouts are rejected because `AudioBuffer` carries no speaker-position or LFE metadata.
- This module provides integrated loudness only. It does not normalize to LUFS, calculate momentary/short-term loudness or LRA.
- The existing `peak` field remains sample peak. When offline mastering is enabled, `mastering.true_peak_dbtp` is a separate windowed-sinc estimate from the mastering stage.
- Measurement uses the final float buffer before PCM16 quantization; TPDF dither is applied later by the WAV writer.

## Reuse in related applications

- **Pytyliki (C11):** a future C API should be a thin, explicitly versioned wrapper over this mono/stereo gating contract and reuse its calibration fixtures.
- **Reaper:** keep musical recipes, seeds and parameter validation in the language/runtime layer; let an audio backend own K-weighting and signal processing. A frontend should consume a versioned report.
- **OPlague:** consume pack metadata for indexing, filtering and quality reports rather than duplicating the renderer.

These are integration directions, not claims that sibling repositories already implement this meter. Sensible follow-up slices are loudness targeting with a peak guard, momentary/short-term meters, LRA and reference matching. Each should land independently with numeric fixtures and no silent format changes.
