# NEXT-10 — Retro-Future Luxury UI / VentuSample

**Date:** 2026-12-04 · **Branch:** feat/retro-future-luxury-ui-v1

## Known / Inferred / Unknown
- **Known:** Qt 6 Widgets UI is in src/mainwindow.cpp; theme is src/mora_theme.hpp; accessibility defaults are in ui_ux.cpp; audio generation is offline.
- **Inferred:** native Qt theme can carry premium sampler chrome while preserving purple action/magenta audio signal semantics.
- **Unknown:** physical HiDPI, GPU/backdrop support and light/dark contrast on target monitors.

| # | Outcome | Dependency / acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Audit Qt window, theme, motion and tests | AGENTS, MainWindow::applyTheme, tokens, UI UX and material tests inspected | Existing theme source may have signature/initializer defects | High | Verified |
| 2 | Define studio visual overlay | Sampler/transport/parameter/readout hierarchy and audio boundaries explicit | Do not change DSP, audio timing or plugin lifecycle | High | Ready |
| 3 | Normalize theme palette source | Exactly one enum palette overload plus bool compatibility wrapper; all fields initialized | API compatibility; preserve Theme values and palette fields | High | Ready |
| 4 | Upgrade Qt chrome and cards | Premium title/status band, metal grouping, XP control depth | Dense controls; no text shrink or hidden commands | Medium | Predicted |
| 5 | Improve responsive behavior | Layout reflow at narrow and wide widths | Existing scrolling may regress; keep vertical scroll | Medium | Predicted |
| 6 | Add theme contract tests | Assert every token non-null and theme parity | Test target may need inclusion in CMake | High | Predicted |
| 7 | Confirm motion/DSP isolation | Motion stays UI-thread only; DSP callbacks untouched | Never change audio worker behavior | High | Predicted |
| 8 | Update design documentation | MORA and desktop design docs align with implementation | Existing docs have conflicting palettes; preserve chosen product accent | High | Predicted |
| 9 | Run Qt unit/build and UI tests | CMake build + CTest and contrast checks | Qt toolkit may not be executable via connector | Medium | Predicted |
| 10 | Open review PR and refresh NEXT-10 | CI and visual QA limitations reported | No merge with pending checks | High | Predicted |


## Implementation evidence
- `src/mora_theme.hpp` now implements a single `palette(Theme)` function with complete 15-field initialization for Amber, Light and Dark themes, while retaining `palette(bool)` compatibility.
- The theme header restores the constants already asserted by `tests/test_ui_materials.cpp` (native backdrop, spacing, target, focus and bounded motion).
- `src/mainwindow.cpp` adds native Qt menu bar, menu, status bar and separator styling that uses existing semantic palette placeholders.
- `tests/test_ui_materials.cpp` now asserts Light/Dark/Amber semantic values.
- Theme and desktop design documentation explains the material overlay and DSP/UI-thread boundary.

**Verification boundary:** Qt build/CTest and physical high-DPI appearance remain to be confirmed by CI and manual device review. No DSP source or worker path was changed.


## CI observation — Windows Qt build

The current Windows Qt job failed at CMake configure before compilation. The log reports that `build/modules/budget-planner` is reused for the same source directory more than once. This visual branch does not modify CMakeLists or subdirectory ownership, so the Qt theme header and QSS have not yet been compiled by that job. Track this duplicate binary-directory mapping as a separate build-system blocker; do not claim the Windows theme validation passed.
