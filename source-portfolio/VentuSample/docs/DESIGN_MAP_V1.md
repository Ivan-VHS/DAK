# VentuSample — Design map v1

**Scope:** portable audio core, optional Qt workstation, offline render/export flow, creative documentation and brand collateral.  
**Primary journey:** Start a creative session → Choose a profile and explicit seed → Import or generate source material → Slice, arrange and shape the signal → Render offline with bounded DSP → Export WAV assets and a versioned pack manifest.

## Information architecture

Sessions → Source crate → Slice and arrange → Generator → Signal path → Render → Pack export → Documentation.

## Primary user journey

1. Start a creative session
2. Choose a profile and explicit seed
3. Import or generate source material
4. Slice, arrange and shape the signal
5. Render offline with bounded DSP
6. Export WAV assets and a versioned pack manifest

## Surface map

### Creative session (session)

Keep creative intent, seed and project status visible

- session identity
- seed and profile
- dirty/saved state
- render history

### Source crate (crate)

Make imported material and its provenance reviewable

- local source browser
- rights/licence metadata
- format and channel details
- source hash

### Slice and arrange (edit)

Shape selected material with clear timing and reversible edits

- waveform canvas
- slice markers
- loop/region view
- semitone and timing controls

### Procedural generator (generate)

Create repeatable material from explicit inputs

- style/profile selector
- seed field
- parameter groups
- variation controls

### Offline signal path (signal)

Show the order and bounds of DSP operations

- DSP graph
- module parameters
- wet/feedback bounds
- RMS and peak protection

### Render and pack export (render)

Produce portable assets with a versioned manifest

- render summary
- PCM16 WAV output
- manifest preview
- export and validation result

![VentuSample design map](../assets/identity/design-map.svg)

## Component and state model

studio-shell · session-header · waveform-canvas · slice-marker · source-card · seed-control · profile-selector · dsp-node · signal-edge · render-meter · pack-manifest-preview · provenance-chip.

State vocabulary: empty-session · source-ready · seed-locked · parameters-dirty · preview-rendering · render-complete · peak-warning · limit-reached · export-ready · manifest-invalid · saved · unsaved.

Keep the seed and profile visible after edits. Distinguish source-ready, preview-rendering, render-complete and export-ready. A peak warning is not the same as a failed render. The source crate retains its provenance and licence metadata.

## Layout and responsive behaviour

- **Desktop:** session header, wide waveform canvas, contextual source/parameter panels and render/manifest footer.
- **Tablet:** waveform remains primary; source and parameters switch as side panels.
- **Compact:** one active editing surface with stacked parameter groups; pin seed and render state.
- Do not make a waveform the sole representation of an edit; slice boundaries and values also need text/handles.

## Interaction and audio presentation

Seed and profile are first-class session data. Preview and committed render are visually distinct. DSP graph order and wet/feedback bounds are explicit. Show peak/RMS units and limit outcomes. Every render context states that processing is offline. No visual affordance implies live capture or a DAW transport when that capability is not present.

## Accessibility and motion

Use 4.5:1 normal-text contrast, 3:1 large-text and focus contrast, visible 2 px focus, 44 px targets where possible, screen-reader names for waveform controls, and reduced-motion support. Motion is short and user-triggered; no perpetual moving waveform.

## Design-system implementation map

| Layer | Contract | Adoption rule |
|---|---|---|
| Brand | waveform/slice mark and exact compound wordmark | preserve VentuSample spelling |
| Tokens | lavender, coral, mint and neutral surfaces | map into Qt theme and supporting surfaces |
| Session | seed, profile and dirty/saved state | keep repeatability context visible |
| Editing | waveform, slices and timing | provide text values and keyboard handles |
| Signal path | offline DSP graph and bounds | show actual process order |
| Export | WAV plus versioned manifest | preview output and provenance before writing |

## Verification gates

Run python tools/validate_identity_map.py. Check both themes, keyboard-only slice editing, 200% text scaling, high-contrast focus, reduced motion, explicit offline state and provenance retention in an exported manifest. Confirm theme changes do not change audio output.