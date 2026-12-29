# NEXT-10 — Retro-Future Luxury UI / Pytyliki

**Date:** 2026-12-04 · **Branch:** feat/retro-future-luxury-ui-v1

## Known / Inferred / Unknown
- **Known:** native Win32 workstation lives in `src/win_gui.c`; `src/mora_theme.h` feeds semantic colors; measurement and C11 contracts have dedicated tests.
- **Inferred:** a stronger metallic frame and context-command rail can be added without changing measurement semantics.
- **Unknown:** physical HiDPI/4K/8K appearance and full theme behavior on real monitor configurations.

| # | Outcome | Dependency / acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Read source/design/test ownership | AGENTS, UI code, theme header, desktop design system and UX tests inspected | Theme docs conflict; keep current action semantics | High | Verified |
| 2 | Define retro-future overlay | Product palette, telemetry colors, target sizes and read-only boundary explicit | Avoid replacing blue/red semantics | High | Ready |
| 3 | Repair/normalize theme token source | One definition per token; all legacy macro aliases resolve | ABI/call-site break; keep legacy macro names | High | Ready |
| 4 | Apply native shell chrome | Title area, surfaces, focus and context actions use tokens | Win32 paint regressions; limit edits to UI paint paths | Medium | Predicted |
| 5 | Keep measurement plane precise | Logs, tables, metrics remain opaque, tabular and motion-light | Decorative layers reduce legibility; disable in data views | High | Predicted |
| 6 | Add theme/token regression assertions | Existing C UX test plus compile target | No Python/JS tests added | High | Predicted |
| 7 | Verify DPI and keyboard layout | Logical client-area and focus paths inspected | Hardware monitor unavailable; mark manual QA pending | Medium | Predicted |
| 8 | Update visual design documentation | Link new standard from current owner docs | Avoid conflicting white/blue/red and Mora overlays | High | Predicted |
| 9 | Run build/tests and diff review | Relevant C tests and project CI | Build tools may be unavailable through connector | Medium | Predicted |
| 10 | Open review PR and refresh NEXT-10 | Branch, commit, CI and limitations reported | Do not merge with pending checks | High | Predicted |


## Implementation evidence
- `src/mora_theme.h` now defines the MORA dark/Imperial and explicit light/XP semantic token families, metal details and complete legacy aliases.
- `src/win_gui.c` resolves the existing Win32 color helper functions from these tokens rather than repeating the light palette as raw RGB values.
- `tests/test_ui_ux_40026.c` includes a Windows-only check for the theme families and source-compatible aliases.
- `docs/MORA_DESIGN_SYSTEM.md` and `docs/DAK_DESKTOP_DESIGN_SYSTEM.md` define the layered design boundary while preserving white/blue/red action semantics and the read-only measurement boundary.

**Verification boundary:** Linux C11 tests can verify the shared UX helper; the new Win32 macro checks require a Windows build. No physical DPI/4K/8K screenshot QA has been performed here.


## CI observation — Windows build

The current Windows desktop job failed at CMake configure before compilation. The log reports repeated declarations of existing targets `pytyliki_qcs`, `pytyliki_budget`, `pytyliki_architecture_atlas`, `pytyliki_k3` and `pytyliki-hardware-syntax-tests` in the repository's CMakeLists. This visual branch does not modify the CMake build file, so the Win32 UI/theme code has not yet been compiled by that job. Keep this pre-existing build-graph conflict as a separate blocker; do not treat the failed configure as a failure of the visual token patch itself.
