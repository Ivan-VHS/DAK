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
| 2 | Define the Mora 2027 semantic token contract | Depends on the repository palette and theme validator | Versioned JSON/CSS tokens; dark and light palettes pass contrast and 44 px contract | Status colors can lose contrast; tune against the actual surface | High | Implemented |
| 3 | Extend the C theme contract with canonical dark/light palettes | Makes C the shared native semantics anchor | C factory functions and unit tests return valid, distinct palettes | Keep API additive; preserve existing callers | High | Implemented · focused C test passed; CI pending |
| 4 | Implement person-free 12-wallpaper vector catalogue | Visual direction and token contract established | 12 unique local SVGs, manifest entries, no external image or font references | Keep file size and SVG complexity bounded | High | Implemented · static regression test added |
| 5 | Apply the unified desktop shell and wallpaper selector | Reuses existing topbar/sidebar/workspace/dialog/dock behavior | Dark default, local persistent wallpaper choice, readable widgets, responsive surfaces | Avoid rewriting existing launcher/window logic | High | Implemented · review/CI pending |
| 6 | Apply the same semantic language to DAK ANTHEM | Desktop tokens and components become stable | Local CSS adapter, no remote font import, mobile targets and reduced-motion retained | Keep mobile information architecture touch-first | High | Implemented · review/CI pending |
| 7 | Apply the shared palette to native Qt desktop adapters | Uses the C semantic palette rather than duplicate brand values | Both Qt entry points consume the versioned C palette; no new privilege claims | Qt may be absent in the build environment; compile/test when available | Medium | Implemented · native CI pending |
| 8 | Add static-asset, CSS and palette regression tests | Needed to prevent asset drift | Tests assert 12 files, valid catalogue, local links, accessibility hooks and palette contract | Static checks cannot replace screenshot comparison | High | Implemented · Node suite pending CI |
| 9 | Run focused C and Node tests plus available native smoke/build checks | Verification before publishing the proposal | Exact commands/results recorded; unavailable Qt/browser checks marked unverified | Toolchain or dependencies may be absent; report exact blocker | Medium | Partial · C theme contract passed in isolated harness; GitHub Actions pending |
| 10 | Update design and implementation documentation; open review PR | Requires verified change set | Forecast refreshed, docs explain layers, PR points to main, no false kernel readiness | Branch protection requires review/CI before merge | High | Implemented · PR will remain unmerged pending checks/review |

## Boundaries and non-goals

- No person, character likeness, copied franchise iconography, real-world ancient script or third-party wallpaper is introduced.
- Wallpapers are original abstract SVG artwork built from geometric orbits, topography, star fields and non-linguistic invented marks.
- The update changes presentation and semantic theme adapters only; it does not grant device authority, fabricate telemetry, or claim a kernel compositor is delivered.
- Preserve existing app IDs, launch contracts, policy boundaries and user data.


## Implementation record

- Added the shared JSON/CSS theme contract and C dark/light palette factories.
- Applied the shared presentation adapter to `desktop/`, `mobile-dak/`, `mora/native/` and `desktop-native/`; app IDs and launch contracts were not changed.
- Added twelve repository-owned abstract SVG wallpapers and a versioned manifest; browser desktop selection persists in `localStorage` under `dak.mora.wallpaper.v1`.
- Removed remote Google Fonts imports from the browser and mobile base styles; no new remote image/font references were added.
- Added `tests/mora-2027-visual-system.test.mjs`; the repository `package.json` test script includes `tests/*.test.mjs`.
- Focused C theme-contract test passed in an isolated host harness using the same palette and validation logic. Full repository CTest, Node regression suite and Qt build are delegated to the GitHub Actions runs for the branch head; they were queued/in progress at the last inspection.
- Full local checkout was unavailable in this execution environment because outbound DNS resolution to github.com failed. Do not treat that as a build failure or as a passed full build.
- The branch changes presentation only. Kernel compositor, display/input stack and provider-backed telemetry remain outside this task's verified scope.
