# VentuSample Music DNA & Reference Engine

## Purpose

The Music DNA panel turns a user-selected local WAV into a measurable production reference. It does not copy the recording or infer information that the signal does not support. The producer chooses the reference influence before applying the profile to the existing generator.

## Analysis

The C++20 offline analyser accepts bounded mono/stereo PCM buffers and reports:

- candidate BPM and normalized onset-autocorrelation confidence;
- transient attacks per second and a suggested density value;
- low / mid / high energy shares (approximate 140 Hz and 2.5 kHz split points);
- stereo side-energy share;
- an optional swing estimate when enough attacks fall in the late-eighth window.

Swing and tempo are estimates, not beat-tracking certification. If the evidence is weak, the panel says that the field is unknown. Musical key, chord progression, source licence and arbitrary transient boundaries are not inferred.

## Applying a reference

The Influence control blends the reference BPM and transient-density guidance into the current generator settings. Swing is blended only when the analyser has enough evidence. Zero influence is a strict no-op. The current genre, key, scale, timbre, seed, sample rate and other creative controls remain producer-owned.

## MPC chop grid

The source Chop Bench supports 4, 8, 16 or 32 equal, deterministic cuts per bar. The legacy four-cut mode remains the default and preserves its existing four-slice ordering, including the Golden Era 0–2–1–3 layout. Higher grids create eighth-, sixteenth- and thirty-second-note cut sequences from the same bounded source buffer. Each cut uses interpolation and short attack/release fades to reduce boundary clicks.

The selected grid is stored in application settings, presets and pack v2 provenance. Existing presets without the new field continue to load as the four-cut default.

## Offline and privacy boundary

All analysis and rendering remain local and offline. The source WAV is read through the existing bounded RIFF/WAVE importer; the Music DNA analyser never opens an audio device, captures microphone input, uploads media or changes the source file.
