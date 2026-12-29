# VentuSample — Identity Profile

## Product truth
VentuSample is a **deterministic offline audio-generation and sample-processing workstation**. The README describes a C11 DSP layer with a C++20 core and an optional Qt 6 native desktop. Sessions combine an explicit seed, a style profile and bounded parameters; the engine renders local audio buffers and exports audio files with versioned metadata.

## Visual identity: Crate / Chop / Print
- **Metaphor:** a crate-digging and sample-editing desk: source material is catalogued, sliced, reshaped, arranged and printed.
- **Palette:** Press Burgundy `#260D22`; Tape Amber `#FFB35C`; Cut Pink `#F05C8D`; Meter Teal `#38C7BA`; Sleeve Cream `#F6E4C7`.
- **Geometry:** record rings, hard-edged slice windows, waveform strips, tape labels and arrangement lanes.
- **Typography:** condensed display lettering for section names; monospaced metadata for seeds, sample offsets and render settings.
- **Graphic signature:** a vinyl-like source disc cut into offset sample slices. Artwork is specific to VentuSample and must not migrate to other repositories.

## Verified product map
- **Production path:** Source → Chop → Pocket → Sound Design → Arrangement → Mix → Print.
- **README-listed operations:** deterministic generation; bounded PCM16 WAV import; four-slice source splitting; semitone resampling; offline filters, saturation, compression and seeded effects routing; peak/RMS/crest/loudness analysis; PCM16 WAV and pack-manifest export; versioned creative-session and preset data.
- **Named surfaces:** `src/main.cpp` (Qt application entry), `src/mainwindow.cpp`, `src/generator.cpp`, `src/audio_suite.cpp`, `src/cineforge_window.cpp`, `src/project_quality.cpp`.
- **Named integration utilities:** `integrations/cockos-reaper/Kora_Track_Health.lua`, `integrations/cockos-reaper/Kora_Marker_Region_Report.lua`.
- **Repository areas present:** `src/`, `modules/`, `tests/`, `assets/`, `examples/`, `schemas/`, `scripts/`, `tools/`, `integrations/`, `docs/`.
- **Workflow files present:** `ci.yml`, `quality-repeatability-native.yml`, `codeql.yml`, `native-audio-evidence.yml`, `cockos-reaper-scripts.yml` under `.github/workflows/`.

## Accuracy boundaries
- This identity focuses on offline deterministic generation and processing; it does not imply cloud rendering or a live performance engine.
- Workflow files and test folders are inventory, not passing statuses or coverage figures.
- The README distinguishes draft release packaging from a published release; no release publication is claimed here.

## Asset isolation
The Crate / Chop / Print vocabulary, record geometry, burgundy/amber/pink palette and waveform motifs belong only to VentuSample.

## Evidence reviewed
`README.md`, `CONTROL_CENTER.md`, `ARCHITECTURE.md`, repository tree on `main`, and the listed workflow paths. Default branch: `main`.
