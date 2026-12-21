# NEXT-10 — Retro-Future Luxury UI / DAK + MORA

**Date:** 2026-12-04 · **Branch:** feat/mora-shell-control-v1

## Known / Inferred / Unknown
- **Known:** PR #374 already adds the MORA Auto/Hybrid/Manual controller, 14 presentation layers and DAK ANTHEM mobile token adapter. Native Qt host, browser MORA and mobile reference are separate surfaces.
- **Inferred:** the new visual refinement can build on existing profiles and not duplicate a new theming system.
- **Unknown:** the current branch may predate newly added mobile-dak files on main; inspect exact tree before editing mobile entry points.

| # | Outcome | Dependency / acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Re-read current MORA branch and mobile tree | AGENTS, current PR, browser shell, mobile and native adapters inspected | Branch may lag main; do not overwrite user commits | High | In progress |
| 2 | Define one cross-shell visual grammar | Four MORA profiles, Symbian/Pocket PC/XP cues and modern adaptation explicit | Keep one product identity | High | Ready |
| 3 | Strengthen MORA component material layer | Use existing 14 tokens and CSS; no schema change needed | Import/export v1 compatibility | High | Ready |
| 4 | Improve Today and command surfaces | DAK ANTHEM mobile concept gets compact Today, status and command bar | Do not imply missing native service | Medium | Predicted |
| 5 | Harmonize MORA desktop app/window chrome | Titlebars, task rails, dock and focus states | Preserve workspace panels and accessibility | Medium | Predicted |
| 6 | Extend responsive tests and screenshots | Narrow/medium/desktop widths, focus, contrast and reduced motion | Browser runtime unavailable in GitHub connector | Medium | Predicted |
| 7 | Update native handoff docs | List Qt/Android adapters and capability boundaries | No kernel/session claim | High | Predicted |
| 8 | Update PR #374 or open a narrow stacked PR | Reviewable DAK visual diff | Avoid mixing native runtime work | Medium | Predicted |
| 9 | Run DAK CI and verify latest run | JS tests, schema parity and repository contracts | CI pending/rate-limited | Medium | Predicted |
| 10 | Report all six repo PRs and remaining QA | Accurate cross-repo status | No background work or unverified claims | High | Predicted |


## Implementation evidence
- `ecosystem/mora/app.js` now renders all fourteen entries from the canonical `SHELL_CONTROL_FIELDS` registry in the Control panel; manual/hybrid locks and the existing import/export schema remain intact.
- `ecosystem/mora/styles.css` adds a unified metal/chrome material pass with safe-area, touch-target and reduced-transparency constraints while preserving profile/theme tokens.
- `mobile/anthem.tokens.css` adds DAK ANTHEM Today/system rail, command bar, softkey and module-tab component contracts, bridged to MORA semantic profile tokens.
- `tests/mora-shell-control.test.mjs` covers all fourteen Control fields and the mobile component material contract.

**Verification boundary:** PR #374 remains a draft; GitHub Actions status is pending at this point. Native Android/Qt rendering and the DAK kernel compositor are not claimed as implemented.
