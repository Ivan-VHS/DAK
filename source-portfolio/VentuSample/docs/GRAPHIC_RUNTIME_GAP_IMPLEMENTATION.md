# Graphic Runtime Gap Implementation — VentuSample

## Scope
The accessible repository is `VentuSample`, a Qt Widgets audio/sample workstation—not a verified Ventu Mobile repository. Do not rename it, assume cross-platform Ventu contracts, or apply mobile-only requirements to another desktop product.

## Read-before-write findings
- Existing visual/native adapter in `docs/visual-system.v1.json`: Qt Widgets.
- Existing visual code: `src/ui_ux.cpp`, `src/ui_ux.hpp`, `src/ui_motion.cpp`, `src/ui_motion.hpp`.
- Existing visual tests: `tests/test_ui_materials.cpp`, `tests/test_ui_motion.cpp`, `tests/test_ui_ux_40026.cpp`.
- Existing design documentation: `docs/README_VISUAL_STANDARD.md`, `docs/UI_UX_SYSTEM.md`.

## Missing implementation targets
1. Reconcile Qt palette, typography, spacing, focus and motion values with the repo's canonical visual-system JSON.
2. Define audio-workstation component contracts: sample/source browser, waveform and selection, transport, processing chain, parameter controls, render/export progress and audio-device/error state.
3. Preserve audio-engine timing and thread boundaries; UI animation must never drive DSP timing or block the audio thread.
4. Add adaptive Qt layouts and high-DPI/text-scale checks; touch-sized controls only in an explicitly supported touch/compact mode.
5. Make meters and performance readouts source-backed; label generated demo signal data.
6. Add visual regression and interaction coverage for theme changes, selection, focus, clipping/overflow and reduced motion.

## Acceptance evidence
- Qt build and existing UI tests pass.
- GUI work does not introduce allocations or blocking work into real-time audio callbacks.
- Product and repository identity remain VentuSample until a distinct Ventu mobile repository is confirmed.
