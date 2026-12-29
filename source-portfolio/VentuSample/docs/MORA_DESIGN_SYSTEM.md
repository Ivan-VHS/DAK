# MORA · VentuSample Audio Workshop 2026

## Product and screen architecture

VentuSample remains a native Qt Widgets workstation, with C++ domain/runtime modules and the existing deterministic offline audio/DSP engine. MORA is a presentation layer only.

- **Workshop / Session Hub:** project identity, BPM, key/scale, selected sampler profile, current render context and recent sessions.
- **Pattern & Sample Bench:** genre/mode, target artifact, sampler profile and deterministic seed.
- **DSP / Quantum Audio Lab:** waveform/spectrum, resampling and local processing controls.
- **Preset Browser:** project presets, curated packs, metadata and compatibility.
- **Render Queue:** tenant/workspace-scoped offline jobs, progress, sample rate, channels, frame count and output destination.
- **Diagnostics & Mastering:** quality checks, evidence, mastering chain and export summary.
- **Settings:** MORA Light/Dark, motion, audio device and accessibility.

## Native architecture

Qt owns the window hierarchy, navigation, widgets, panels and theme selection. The existing creative session and generator core own project state and deterministic generation. DSP/audio workers own processing; no theme transition, visual effect, panel animation or UI callback may execute in an audio callback or mutate DSP buffer state.

## MORA materials and motion

VentuSample keeps a violet primary identity and muted mint secondary signal over the shared charcoal / warm porcelain surfaces. Group boxes and controls use brushed edges, clear pressed states and opaque reading surfaces. Hit targets remain 44 logical px. Feedback is bounded to 80–140 ms, panels to 240 ms and context movement to 380 ms; expressive motion remains optional. Reduced-motion and eco visuals cap non-essential transitions at 80 ms.

## Platform behavior

Qt Widgets remains the cross-platform desktop UI. Responsive composition should collapse secondary inspectors below the audio workspace at narrower window widths. High-DPI scaling stays under Qt/platform control. A mobile application is not implied by the desktop Qt target; mobile presentation belongs to a separately scoped native client.

## Verification

The repaired `src/mora_theme.hpp` exposes the palette and geometry constants consumed by `tests/test_ui_materials.cpp`. Run the CMake build and all existing C++ tests after this adapter change. No generator, preset, render, DSP or audio-callback semantics are changed by the theme layer.
