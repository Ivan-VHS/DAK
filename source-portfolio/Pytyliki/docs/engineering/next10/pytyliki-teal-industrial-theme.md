# NEXT-10 — Pytyliki Teal Industrial visual refresh

**Outcome:** apply the supplied five-color theme to native UI tokens, web surfaces and first-party product graphics without changing diagnostics or measured-data semantics.

## Known / Inferred / Unknown

- **Known:** `src/win_gui.c` consumes semantic roles from `src/mora_theme.h`; the previous native dark palette was gold/black and the light profile was warm brown.
- **Known:** `site/index.html` and `control-center/styles.css` had independent gold accents; authored SVGs used mixed blue, amber and coral accents.
- **Inferred:** the five supplied colors are the intended brand palette for Pytyliki UI chrome, not a replacement for status and measurement colors.
- **Unknown:** whether a Windows live-window qualification runner is available in the current environment.

## Rolling ten-stage horizon

| # | Stage / outcome | Acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect theme owners, UI entry points and product graphics | Source and asset inventory identifies actual consumers | Preserve domain-specific data colors | High | Verified |
| 2 | Define five-color semantic contract | CSS tokens, JSON and design note agree | Keep shared IVHS palette unchanged | High | Verified |
| 3 | Apply native dark/light semantic tokens | Existing macro names and UI mode remain compatible | Retain old aliases | High | Verified |
| 4 | Add contrast regression assertions | New pairings meet 4.5:1 | Windows macro checks remain platform-gated | High | Implemented |
| 5 | Share web tokens between product surfaces | Site and Control Center consume one token file | Check relative paths | High | Implemented |
| 6 | Rework Control Center | Gold UI accents removed; responsive/reduced-motion rules retained | Verify in browser | High | Implemented |
| 7 | Rework public product site | Dark canvas, teal panels and accessible actions | Inspect complete rendered page | High | Implemented |
| 8 | Recolor first-party brand and README diagrams | SVG XML valid; original viewBox and meaning preserved | Keep measured audio data colors untouched | Medium | Implemented |
| 9 | Run source, style and native verification | Palette assertions, CTest and XML checks report exact results | Windows live-window runner may be unavailable | Medium | Predicted |
| 10 | Review complete diff and publish for review | One coherent PR; CI state recorded | Keep main unchanged pending review | High | Predicted |

## Receding-horizon update

The implementation now covers native theme headers, the UI contrast test, shared web tokens, Control Center, product site and the principal brand / architecture / README SVG family. The final verification stage must fetch the persisted branch content, validate changed SVG files as XML, confirm no unintentional changes to audio/measurement graphics, and inspect the resulting CI run before merge.
