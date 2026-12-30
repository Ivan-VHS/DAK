# NEXT-10 — Retro-Future Luxury UI / OPlague

**Date:** 2026-12-04 · **Branch:** feat/retro-future-luxury-ui-v1

## Known / Inferred / Unknown
- **Known:** main native Slint entry is under apps/desktop/ui; secondary Tk theme and motion tests exist; OPlague is read-only.
- **Inferred:** the existing graphite/cyan/amber material can be sharpened with XP window cues and Symbian menu clarity.
- **Unknown:** exact runtime selection between legacy Slint and apps/desktop Slint targets until build manifest review.

| # | Outcome | Dependency / acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Audit native Slint/Tk entry points | AGENTS, both Slint paths, theme and tests inspected | Legacy/current UI files differ; follow build manifest | High | Verified |
| 2 | Define read-only visual contract | Cyan structure, amber attention, red danger and evidence truth explicit | No false driver or scan status | High | Ready |
| 3 | Extend shared theme material tokens | Metal edges, frame, glass fallback, compact command style | Existing contrast assertions must stay green | High | Ready |
| 4 | Refine canonical Slint shell | Title, navigation, action and inspector styles | Slint syntax/build version constraints | Medium | Predicted |
| 5 | Align Tk workbench theme | Shared tone/spacing/focus semantics | Do not create second identity | Medium | Predicted |
| 6 | Update SVG preview and design docs | Concept clearly labelled; data remains unknown when absent | Don't imply live hardware telemetry | High | Predicted |
| 7 | Add visual contract tests | Assert tokens, status and 44 px targets | Keep existing tests compatible | High | Predicted |
| 8 | Run Slint/Tk and safety tests | Build target + unit tests; no hardware mutation | Native Slint toolchain may be unavailable | Medium | Predicted |
| 9 | Review accessibility and adaptive constraints | Focus, touch, keyboard, 2-pane behavior inspected | Physical HiDPI QA remains manual | Medium | Predicted |
| 10 | Open review PR and refresh NEXT-10 | Report branch, changes, tests and blockers | No merge until checks pass | High | Predicted |


## Implementation evidence
- `apps/desktop/build.rs` compiles the canonical Slint surface `apps/desktop/ui/app.slint`; the Slint title/header/navigation surfaces now use more defined graphite/metal framing, 44 px controls and a restrained amber action treatment.
- `ui_theme.py` exposes `MATERIAL_TOKENS` for chassis/frame/opaque/glass surface/edge and softkey geometry. The original `PALETTES["dak"]` values and semantic status tests remain unchanged.
- `tests/test_ui_theme.py` now asserts the material token contract and verifies the existing brand colors remain intact.
- Documentation links the shared visual standard and reiterates the read-only/product-safety boundary.

**Verification boundary:** source changes are committed on this branch; Cargo/Slint and Python CI must provide the build/test evidence. Hardware behavior and native visual QA have not been exercised in this session.
