# Engineering forecast: ONE post-production system

**Workstream:** VentuSample / Offline DSP and desktop workflow  
**Integration branch:** `feature/one-knob-post-production`  
**Scope:** WAV stem mixing, macro post-processing, stereo mastering, reporting and export.

## Delivery sequence

1. Establish one shared ONE profile and option model with bounded controls.
2. Implement deterministic mono/stereo stem validation and offline summing for up to 64 tracks.
3. Add per-track gain, pan, start offset, mute and solo.
4. Add profile-driven tonal shaping and transient control.
5. Add stereo-linked dynamics with a shared detector/envelope.
6. Add compensated harmonic saturation and low-frequency-aware stereo width.
7. Reuse the existing integrated loudness analyzer for bounded loudness matching.
8. Reuse the existing oversampled true-peak mastering stage and expose its report.
9. Add a Qt desktop dialog for stem editing, render, A/B waveform view and WAV export.
10. Add regression tests for bypass, invalid-input transactionality, determinism, profiles, limiter ceiling, short clips, panning, offsets and solo/mute.

## Evidence and release gate

- Core and UI sources must be included in the native CMake targets.
- The ONE test target must be registered with CTest.
- Confirm compilation with the project's C++20 warning profile and the optional Qt desktop target.
- Run the complete existing CTest suite and verify a rendered WAV in a clean build.
- Keep this work offline-only until a separately reviewed real-time audio architecture exists.

**Current implementation status:** Source, CMake/UI wiring, profile engine and regression cases are prepared on the feature branch. No complete build/test evidence has been recorded for this revision. Full CMake/CTest and Qt compilation remain release-gate checks; queued GitHub Actions results must be inspected before release readiness is claimed.
