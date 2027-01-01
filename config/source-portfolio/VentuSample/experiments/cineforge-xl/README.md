# CINEFORGE XL — recovered standalone prototype

**Status:** experimental source snapshot; not wired into the VentuSample application or build graph.

This prototype generates deterministic offline audio packs from procedural synthesis. It contains three profiles (East Coast Pocket, Harlem Dip-Trap, and Boom Bap Crate), stereo 48 kHz rendering, separate mix/stem output, MIDI event export, one-shot families, and per-render JSON manifests.

## Integration boundary

- The current VentuSample CINEFORGE implementation remains authoritative.
- This file is kept in an isolated experiment directory to preserve the alternate XL rendering pass for review.
- No existing source, public API, project configuration, preset, or build target is modified.
- The generated WAV/MIDI packs and Windows binaries are not committed here.

## Verification status

The source was recovered from the working-file library and checked for the expected standalone entry point and output-manifest routines. It has **not** been built or run against the current VentuSample toolchain in this change. Treat it as a prototype until dependencies, compiler standard, output parity, audio measurements, and regression tests are reviewed.
