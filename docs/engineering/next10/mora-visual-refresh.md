# NEXT-10 Forecast — Mora Visual Refresh

**Repository:** `Ivan-VHS/DAK`  
**Branch:** `chore/mora-visual-audit-2026-12`  
**Baseline:** `main`, inspected 2026-12-04  
**Scope:** DAK desktop/Mora browser UI, repository visual assets and reproducible screenshots. DAK ANTHEM mobile is a separate identity and is not part of the desktop redesign.

## Known / Inferred / Unknown

### Known
- The DAK root host maps `/mora/` to `mora/index.html`, but the tracked `mora/` directory contains only `apps.json`.
- The candidate larger browser shell is under `ecosystem/mora/`; its entry point has missing CSS/module references and an undefined accent identifier.
- The preview launchers and Mora workflow refer to stale or inconsistent paths.
- The four README WebP previews exist and were visually inspected; root-level screenshot automation does not.
- The visual source documents disagree on the exact Mora accent: warm Amber tokens in `docs/MORA_AMBER_DESIGN_SYSTEM.md` versus saturated gold in the active CSS.

### Inferred
- DAK/Mora is the intended target because the supplied brief explicitly references DAK Desktop and Duck Visual Shell. The exact screenshot target (browser shell, Qt host application, or both) still needs a repository-level decision.
- `ecosystem/mora/` is the strongest candidate for the current browser UI because it contains the complete HTML/CSS/JS source and browser test, but it is not presently runnable through the documented route.

### Unknown
- Whether missing `category-shell.js`, `jora.js` and `news-feed.css` are intended to be restored, relocated, or removed through a planned architectural migration.
- Which Mora theme token document is currently authoritative for new implementation.
- Whether a Qt screenshot should be captured on Linux or Windows, and which display/DPI profiles are release requirements.
- Whether the README WebP previews were captured from a released build or are manually prepared design previews.

## Rolling ten-stage horizon

| # | Stage / outcome | Dependency and evidence gate | Risk / fallback | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inventory repository assets, docs, runtime roots, CI and launch scripts | Recursive tree + source inspection; asset list and exact path evidence | Submodule and generated files may require separate treatment | High | **Verified** |
| 2 | Review existing README previews and core SVG structure | Inspect four WebP previews; check viewBox, title/desc, remote refs and scripts in core SVGs | Source lint does not replace rendering every vector asset | High | **Verified** |
| 3 | Select a runnable canonical screenshot target | Host route must resolve to a real HTML entry point; module graph and static dependencies must load; no uncaught page errors | Current root host and candidate browser shell disagree; stop capture if unresolved | High | **Blocked** |
| 4 | Restore the selected runtime boundary | Focused host/launcher/path changes and explicit disposition for missing files; add regression checks for 200/404 and module loading | Missing modules may belong to another repository or migration; do not invent replacements | Medium | Predicted |
| 5 | Reconcile the Mora visual source of truth | One versioned theme source; documented palette roles; contrast tests for normal/large text and focus | Do not replace DAK gold without confirming brand ownership | Medium | Predicted |
| 6 | Add deterministic browser capture infrastructure | Declared Playwright version/browser install; isolated capture settings; stable clock/data; cleanup in finally | Browser dependency may require CI-specific install/cache configuration | High | Predicted |
| 7 | Capture real desktop interaction states | Nine-scene matrix in the audit report; each scene tied to an existing control/action and screenshot assertion | Skip unsupported scenes rather than fabricate UI or telemetry | Medium | Predicted |
| 8 | Capture mobile and DPI/responsive states | 390×844 DPR 2 and agreed desktop/high-DPI profiles; no overflow/clipping | CSS base-size and layout behavior may require a separate accessibility fix | Medium | Predicted |
| 9 | Optimize and document confirmed assets | Pixel dimensions, file type, bytes, SVG lint, relative links, updated README captions | Preserve subproject ownership, licences and unrelated screenshots | High | Predicted |
| 10 | Close review with reproducible CI evidence | Re-run tests, capture checks, link checks, visual spot-check and diff review; publish only after successful gates | No screenshots are accepted until runtime and image inspection pass | High | Predicted |

## Dependency graph

```text
Canonical target decision
          |
          v
Host route + static serving + module graph repair
          |
          v
Browser smoke test / no console errors
          |
          +---------------------+
          |                     |
          v                     v
Theme source decision     Playwright capture harness
          |                     |
          +----------+----------+
                     v
           Real UI scene capture
                     |
                     v
     Image inspection + responsive / a11y checks
                     |
                     v
      README / docs / asset migration and CI
                     |
                     v
              Final review
```

## Current execution result

Stages 1 and 2 are complete. Stage 3 is blocked by concrete repository path and dependency inconsistencies recorded in `docs/VISUAL_ASSET_AUDIT_2026-12.md`. No production assets or runtime files were modified. The next ready engineering work is to establish the canonical page/host mapping and restore its real module graph before creating any new screenshot.
