# Kaskad Chromatic Harmony adoption — VentuSample

**Status:** repository-specific integration profile v1.0.0  
**Canonical theory:** [Kaskad Chromatic Harmony v1](https://github.com/Ivan-VHS/Kaskad/blob/main/docs/KASKAD_CHROMATIC_HARMONY_THEORY_V1.md)  
**Machine profile:** [kaskad-chromatic-adapter.v1.json](../design-system/kaskad-chromatic-adapter.v1.json)

## Scope and palette ownership

Qt audio-studio chrome, sample browser, generator controls, presets and non-real-time status surfaces. The existing src/mora_theme.hpp and Qt theme adapter remains the token authority. IVHS Triad 22 is the shared base contract; this adapter adds perceptual geometry, hue relations, contrast checks and constrained palette optimization without silently replacing local product tokens.

## Semantic role bindings

- **page:** existing Qt dark/light/amber page tokens.
- **surface:** studio panels.
- **text:** control and label tokens.
- **brand:** theme primary action.
- **focus:** theme keyboard-focus token.
- **status:** existing error/warning/success roles.

## Non-recolorable domain information

- Preserve waveform and spectral colors as audio data.
- Preserve meter levels, clipping and DSP measurement meaning.
- Preserve sample content, render output, preset values and plugin lifecycle.
- Preserve audio callback and worker-thread safety.
- Keep status meaning paired with text, icon, shape or pattern.
- Treat hue as undefined when OKLab chroma C ≤ 0.0001; do not force neutral colors onto a hue circle.
- Verify actual foreground/background contrast: 4.5:1 normal text and 3:1 large text.
- KCH's weighted score is a context-specific decision aid, not an objective proof of beauty.

## Forge Shells adaptation

OBSIDIAN_MONOLITH for focused controls; CRYO_ATLAS for sample/preset browsing; AMBER_FURNACE only as an explicitly labelled creative theme, never as telemetry.

Selected archetypes: OBSIDIAN_MONOLITH, CRYO_ATLAS, AMBER_FURNACE. The uploaded source marks its Reaper/.ka syntax as reconstructed; it is a design sketch until checked against the reference runtime. Fault/busy/calm states must come from the real domain provider, never from load percentage alone.

Glass budget: No blur behind waveforms, spectra, parameter controls or render logs; keep audio-critical canvas opaque.

## Acceptance checks

Qt material tests, DSP/audio regression suite, theme contrast and sample-preview/render workflows.

The JSON profile is the machine-readable adapter contract. Canonical equations and model definitions remain owned by Kaskad; this repository owns its role mapping, local token source and domain-specific regression checks.
