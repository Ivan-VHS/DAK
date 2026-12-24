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
| 7 | Define source-driven sprite import and atlas packing contract | Two-fighter source manifest, root-centre pivots, frame timing and hit/hurt-box requirements validated | High | Implemented; source art pending |
| 8 | Export production RGBA atlases and authored clips | Approved source art, eight states per fighter, deterministic atlas pages and alpha/palette checks pass | Medium | Blocked: no approved source art |
| 9 | Wire a platform presenter to the DAK packet builder and golden-frame regression | X11/platform backend consumes `dak_game_render_build_frame`; fixed-seed screenshots pass visual diff | Low | Pending: no app-level X11 host |
| 10 | Qualify a playable Potreby build | Reproducible match, performance, accessibility and rollback evidence | Low | Predicted |

## Known / Inferred / Unknown

- **Known:** DAK owns game-specific integration and currently has a bounded deterministic 2D simulation core. Reaper owns the policy language and provides the policy validation runtime.
- **Known:** the source standard contains 100 rules grouped into seven sections; all source rules are preserved. Human-specific rules 2, 20, 29 and 52 have explicit nonhuman overrides.
- **Known:** the active app roster contains Ivan and Mora, with no art bindings. The latest repository state explicitly removed retired fighter concepts and registered artwork; this pipeline does not restore them.
- **Inferred:** `apps/potreby` is the appropriate home because no standalone Potreby repository is available in the connected GitHub account.
- **Unknown:** approved source artwork, raster atlas, authored animation clips, move/hitbox/frame-data assets, arena artwork and a production X11 presentation host for the app-level package.

## Delivery boundary

This increment delivers the current roster/profile contracts plus a source-driven sprite import and atlas-packing pipeline. No retired artwork or replacement placeholder art is included. Production atlas generation, X11 presentation integration, golden-frame visual regression and playable qualification remain blocked pending approved artwork and a platform host. CI status is reported only after GitHub runs on the exact branch head.
