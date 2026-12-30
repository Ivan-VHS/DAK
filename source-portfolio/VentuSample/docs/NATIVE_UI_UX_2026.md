# VentuSample — Native UI/UX Standard 2026

## Product surface
VentuSample is a native Qt 6 audio/sample workstation. Its interface must foreground creative-session flow, sample-pack generation, sample sources, arrangement/tempo/key, DSP/audio analysis, CineForge, MIDI export, plug-ins and diagnostics. The audio engine and musical data stay independent from UI presentation.

## Visual system — IVHS Triad 22
Use a light-first shell: Bright Ivory page (#FCFBF7), white surfaces (#FFFFFF), Alabaster panels (#F2F2F0), Pitch Black text (#0A0A0A), Iron Fog secondary text (#4A4A4A), Silver Hairline borders (#D4D4D4), Solar Punch primary actions (#FFE600) with black text, Lemon Mist selection (#FFF9B0). Keep waveform, spectrum, loudness, phase and sample pixels in their true data colours; palette applies to controls and chrome only. Provide a dark theme for users who prefer it.

## Information architecture
- Session home: recent projects, create/open session and output destination.
- Generator: genre/style, BPM, key, scale, target (loop/melody/drums/bass/one-shot) and sampler profile.
- Source & sample editor: source sample, pitch/mix, preview and non-destructive edits.
- Pack builder: pack contents, metadata, export and validation.
- Labs: DSP, quantum audio, stochastic routing, mastering and audio suite.
- Presets/plugins, diagnostics and settings.

## Interaction contract
- Generation controls must show the output path and selected profile before launch.
- Long-running generation/render work must not block the Qt event loop; show progress and safe cancellation semantics.
- Preserve undoable session edits and non-destructive source handling.
- Keep numerical values and slider labels synchronised; provide keyboard entry alongside sliders.
- Motion may support BPM synchronisation, but obey reduced-motion and eco-visual preferences.
- Never recolour signal data as decorative branding.

## Native implementation
Continue with Qt 6 Widgets and the existing C++20 core. Theme adapters must remain presentation-only; do not add React/Electron or audio work in UI callbacks.

## Acceptance checks
Build the Qt desktop target, run preset/UI motion/UI UX tests and audio regression tests. Check 4.5:1 body contrast, keyboard operation, 200% font scaling, reduced-motion and responsiveness during generation.
