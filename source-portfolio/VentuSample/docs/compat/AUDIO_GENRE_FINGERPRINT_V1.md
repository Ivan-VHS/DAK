# Pytyliki audio genre-envelope analysis v1

**Status:** Implemented as an offline, read-only C11 companion API. It is an audio-envelope compatibility estimator, not automatic genre classification.

## API

- Header: `src/compat/pytyliki-dsp/audio_genre.h`
- Implementation: `src/compat/pytyliki-dsp/audio_genre.c`
- Function: `pytyliki_audio_genre_compare_v1`
- Library: `ventusample_pytyliki_dsp`

The function consumes the existing `pytyliki_audio_analysis_v1` report and a caller-supplied profile. It derives normalized low/mid/high power shares from the descriptive band-RMS fields and evaluates those shares, crest-factor bounds and optional stereo-correlation bounds.

## Scoring

Each configured dimension is scored from 0–100 against an inclusive range. In-range values score 100; values outside the range lose score linearly over a bounded tolerance. The aggregate is a weighted mean. Missing stereo correlation is excluded from the aggregate and lowers confidence; profiles may require stereo correlation explicitly.

A zero-energy buffer, malformed report, non-finite measurement, invalid bounds or invalid weight set is rejected. Output is assigned only after successful evaluation.

## Boundaries

- The analysis is synchronous, allocation-free and read-only.
- The score compares measured properties to a declared envelope; it does not discover a genre, source, era, location or cultural provenance.
- Band RMS values inherit the first-order 160 Hz / 5 kHz analysis limitations documented by `AUDIO_DSP_CORE_V1.md`.
- This API does not perform BPM or onset detection, swing estimation, harmonic analysis, source separation, LUFS metering or audio processing.
- No device, driver, network or real-time audio access is introduced.

## Verification

CTest target: `offline-audio-genre-v1-tests`. Fixtures cover exact envelope matches, missing stereo confidence, required stereo rejection, malformed bounds, silence and non-finite measurements.
