# VentuSample visual profile — 1993–2026

**Scope:** native Qt 6 Widgets workstation, offline rendering workflow, README diagrams and visual documentation.

## Product character

VentuSample is a local procedural sample generator and offline WAV processor. Its interface is a working sound desk: users should understand the sound identity, timing and groove, processing chain, output level and export state without mistaking it for a real-time DAW.

The visual evolution combines:
- **1993 instrument panels:** explicit scales, labels, unit-bearing parameter controls, aligned meter readouts and stable frames.
- **2003 sampler workstation:** direct manipulation, compact module navigation, tactile control feedback and dense but deliberate parameter groupings.
- **2016 responsive tools:** clear typographic hierarchy, reflowing control groups, predictable dialogs and progressive disclosure.
- **2026 native quality:** device-independent sizing, HiDPI, keyboard traversal, contrast checks, reduced motion and accessible status reporting.

## Identity and semantic colors

Use the checked-in native theme contract and its documented product variants. Preserve the current semantic separation:
- primary action and navigation follow the selected product theme;
- audio signal emphasis remains audio-domain-specific;
- mint/teal is a visible focus language where the active theme defines it;
- red/coral communicates clipping, error, destructive or safety feedback;
- waveform, meter, plugin artwork and sample material retain their actual data colors and are never recolored to match shell chrome.

The design references in the repository include AETHER-ANAS, Mora Revival and earlier purple/mint/magenta theme work. Their differing color statements are not collapsed into an undocumented global palette change. The native theme source and the product-specific convergence document must be reconciled in a separate, test-backed palette decision before changing runtime colors.

## Layout and component rules

- Keep the primary route visible: identity → source material → groove / texture → master → export.
- Separate inputs and controls from logs, render results, file lists and evidence.
- Use opaque cards for dense parameters and meters. Glass is limited to transient chrome with an opaque fallback.
- Every slider exposes a label, accessible name, displayed value and units where applicable.
- Prefer a 4 px spacing base and the 4/8/12/16/24/32/48 rhythm.
- Actions aim for 44 px targets; preserve native text scaling and keyboard focus.
- Busy, complete, cancelled and failed states must be explicit text and cannot be inferred from color alone.
- Keep the generator scrollable; reflow / scroll instead of hiding controls on narrow windows.

## Motion and audio boundary

Controller acknowledgement must be immediate. Normal feedback stays within the existing motion contract; reduced-motion / Eco modes remove nonessential spatial motion and cap retained fades at 80 ms. Motion and beat visualization run on the UI thread only. Never run animations, timers or GUI work inside DSP callbacks, audio buffers or generator workers.

A waveform or meter is valid only when driven by an actual preview / render buffer and accompanied by units and a textual equivalent. The audio engine is offline; do not imply external DAW transport or real-time audio processing.

## Asset truth

- Architecture illustrations are labelled as illustrations, not application screenshots.
- Actual application captures remain under `assets/screenshots/` and must be refreshed from a freshly built Qt application.
- Demo waveforms and values are labelled as illustrative; no fabricated peak, RMS, LUFS or clipping values are presented as measured output.

## Era synthesis

| Era | Keep | Improve for 2026 |
|---|---|---|
| 1993 | instrument labels, scales and explicit meters | use vector rendering and textual equivalents |
| 2003 | sampler directness and tactile controls | 44 px targets and semantic focus states |
| 2016 | responsive composition and hierarchy | reflow without hiding parameter controls |
| 2026 | native accessibility, HiDPI and motion preferences | preserve DSP determinism and offline execution boundaries |

See [UI/UX 2026 convergence](UI_UX_2026_CONVERGENCE.md), [UI Motion](UI_MOTION.md) and [Architecture](ARCHITECTURE.md) for product-specific implementation contracts.
