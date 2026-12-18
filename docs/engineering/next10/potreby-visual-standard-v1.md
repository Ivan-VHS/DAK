# NEXT-10 — Potreby visual standard v1

**Goal:** integrate the source 100-rule visual standard, replace human anatomy with abstract creature identities, and enforce screenshot-safe presentation through Reaper and native validation.

| # | Stage | Acceptance evidence | Confidence | Status |
|---:|---|---|---|---|
| 1 | Inspect repository ownership and game substrate | DAK tree, Reaper integration docs and DAK Game Engine Core inspected | High | Verified |
| 2 | Translate style rules into declarative contracts | Profile/fighter/arena/HUD/animation/VFX/roster contracts written | High | In progress |
| 3 | Implement Reaper validators and conformance cases | Reference runtime and VM print PASS | Medium | In progress |
| 4 | Add native C17 profile validator | Warning-clean build and negative tests under sanitizers | High | In progress |
| 5 | Add Potreby package and two-fighter roster | Manifest lists Ivan and Mora; public callsigns and original SVG source shapes are present | High | Verified |
| 6 | Run remote CI on exact branch head | All workflow jobs green | Medium | In progress |
| 7 | Build raster atlas from the new SVG creature sources | Atlas size, padding, palette and bleed checks execute in CI | Medium | Ready |
| 8 | Create raster atlases from SVG creature sources and add an arena source | Atlas files, padding, palette and provenance checks pass | Medium | Predicted |
| 9 | Integrate renderer, HUD, animation and golden-frame visual regression | Match screenshots and frame captures pass visual diff | Low | Predicted |
| 10 | Qualify a playable Potreby build | Reproducible match, performance, accessibility and rollback evidence | Low | Predicted |

## Known / Inferred / Unknown

- **Known:** DAK owns game-specific integration and currently has a bounded deterministic 2D simulation core. Reaper owns the policy language and provides the policy validation runtime.
- **Known:** the source standard contains 100 rules grouped into seven sections; all source rules are preserved. Human-specific rules 2, 20, 29 and 52 have explicit nonhuman overrides.
- **Known:** Ivan is a five-piece floating mineral shard assembly (AXIS-7); Mora is a toroidal ribbon-knot with three prisms (LOOM-3). Both original SVG sources and callsign-only screenshot policy are in the package.
- **Inferred:** `apps/potreby` is the appropriate home because no standalone Potreby repository is available in the connected GitHub account.
- **Unknown:** renderer, raster sprite atlases, arena artwork, move/hitbox/frame-data assets and playable match entry point. SVG sources still need raster-atlas generation and runtime import.

## Delivery boundary

This increment delivers two original abstract creature SVG sources plus policy/data and validation contracts, not a finished raster/animated fighting game. Renderer and atlas integration remain separate gates. CI status is only reported after GitHub runs on this branch.
