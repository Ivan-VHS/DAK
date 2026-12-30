# VentuSample genre-envelope profile analysis v1

**Status:** implemented numeric-profile comparison API; no automatic genre classification.

## API

- Header: `src/analysis/genre_profile_v1.h`
- Implementation: `src/analysis/genre_profile_v1.c`
- Function: `ventusample_audio_genre_compare_v1`
- Library target: `ventusample_signal_analysis`

The function consumes a previously calculated `ventusample_audio_analysis_v1` report and a caller-supplied numeric profile. It derives normalized low/mid/high power shares from descriptive band-RMS fields and evaluates those shares, crest-factor bounds and optional stereo-correlation bounds.

## Scoring

Each configured dimension is scored from 0–100 against an inclusive range. In-range values score 100; out-of-range values lose score linearly over a bounded tolerance. The aggregate is a weighted mean. Missing stereo correlation is excluded from the aggregate and lowers confidence; profiles may explicitly require stereo correlation.

A zero-energy buffer, malformed report, non-finite measurement, invalid bounds or invalid weight set is rejected. Output is assigned only after successful evaluation.

## Boundaries

- The analysis is synchronous, allocation-free and read-only.
- The score compares measured properties to a declared numeric envelope; it does not discover a genre, source, era, location or cultural provenance.
- Band RMS values inherit the first-order 160 Hz / 5 kHz analysis limitations documented in [Signal-analysis core v1](SIGNAL_ANALYSIS_V1.md).
- This API does not perform BPM or onset detection, swing estimation, harmonic analysis, source separation, LUFS metering or audio processing.
- No device, driver, network or real-time audio access is introduced.

## Verification

Focused CTest coverage includes exact envelope matches, missing stereo confidence, required-stereo rejection, malformed bounds, silence and non-finite measurements. The branch CI has not yet reported a final pass.
