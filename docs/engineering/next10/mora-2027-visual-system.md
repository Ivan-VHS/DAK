# NEXT-10 — MORA 2027 visual system

**Task:** unify the supplied person-free Duck OS / Mora reference across DAK presentation surfaces and introduce an original abstract wallpaper set.
**Branch:** `feat/mora-2027-visual-system`
**Baseline:** `main@c4151c61760093f71040a6702823329ec35997dc`
**Acceptance:** one semantic palette shared by browser/mobile/native host adapters; a usable 12-wallpaper desktop catalogue with local selection; no character artwork or third-party setting marks; regression coverage; no claims that a preview is the kernel compositor.

## Known / Inferred / Unknown

- **Known:** `desktop/` is the public desktop preview; `mobile-dak/` is the touch-first PWA; `desktop-native/` contains the Qt host; `foundation/mora_theme_contract.c` already validates contrast and 44 px targets.
- **Known:** the current browser and mobile styles load remote Google Fonts; the browser uses legacy blue/neon surfaces and the native host hardcodes black/yellow styling.
- **Inferred:** the user-provided screenshot is the new visual reference for Mora: matte graphite, white/ivory content, restrained yellow selection, top status strip, launcher rail, widgets and dock.
- **Unknown:** no evidence in this task that the DAK kernel compositor is wired to these presentation layers; target-device rendering and visual regression screenshots are not available in this run.

## Rolling stages

| # | Outcome | Dependency / reason | Acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Reconcile desktop, mobile and native entry points | Required before choosing integration boundaries | Source paths and maturity boundaries identified | Stale docs disagree; follow actual tracked build paths | High | Verified |
| 2 | Define the Mora 2027 semantic token contract | Depends on the repository palette and theme validator | Versioned JSON/CSS tokens; dark and light palettes pass contrast and 44 px contract | Status colors can lose contrast; tune against the actual surface | High | Ready |
| 3 | Extend the C theme contract with canonical dark/light palettes | Makes C the shared native semantics anchor | C factory functions and unit tests return valid, distinct palettes | Keep API additive; preserve existing callers | High | Predicted |
| 4 | Implement person-free 12-wallpaper vector catalogue | Visual direction and token contract established | 12 unique local SVGs, manifest entries, no external image or font references | Keep file size and SVG complexity bounded | High | Predicted |
| 5 | Apply the unified desktop shell and wallpaper selector | Reuses existing topbar/sidebar/workspace/dialog/dock behavior | Dark default, local persistent wallpaper choice, readable widgets, responsive surfaces | Avoid rewriting existing launcher/window logic | High | Predicted |
| 6 | Apply the same semantic language to DAK ANTHEM | Desktop tokens and components become stable | Local CSS adapter, no remote font import, mobile targets and reduced-motion retained | Keep mobile information architecture touch-first | High | Predicted |
| 7 | Apply the shared palette to native Qt desktop adapters | Uses the C semantic palette rather than duplicate brand values | Both Qt entry points consume the versioned C palette; no new privilege claims | Qt may be absent in the build environment; compile/test when available | Medium | Predicted |
| 8 | Add static-asset, CSS and palette regression tests | Needed to prevent asset drift | Tests assert 12 files, valid catalogue, local links, accessibility hooks and palette contract | Static checks cannot replace screenshot comparison | High | Predicted |
| 9 | Run focused C and Node tests plus available native smoke/build checks | Verification before publishing the proposal | Exact commands/results recorded; unavailable Qt/browser checks marked unverified | Toolchain or dependencies may be absent; report exact blocker | Medium | Predicted |
| 10 | Update design and implementation documentation; open review PR | Requires verified change set | Forecast refreshed, docs explain layers, PR points to main, no false kernel readiness | Branch protection requires review/CI before merge | High | Predicted |

## Boundaries and non-goals

- No person, character likeness, copied franchise iconography, real-world ancient script or third-party wallpaper is introduced.
- Wallpapers are original abstract SVG artwork built from geometric orbits, topography, star fields and non-linguistic invented marks.
- The update changes presentation and semantic theme adapters only; it does not grant device authority, fabricate telemetry, or claim a kernel compositor is delivered.
- Preserve existing app IDs, launch contracts, policy boundaries and user data.
