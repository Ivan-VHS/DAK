# NEXT-10 — Potreby visual standard v1

**Goal:** integrate the source 100-rule visual standard as a DAK fighting-game package with Reaper policy and native profile validation.

| # | Stage | Acceptance evidence | Confidence | Status |
|---:|---|---|---|---|
| 1 | Inspect repository ownership and game substrate | DAK tree, Reaper integration docs and DAK Game Engine Core inspected | High | Verified |
| 2 | Translate style rules into declarative contracts | Profile/fighter/arena/HUD/animation/VFX/roster contracts written | High | In progress |
| 3 | Implement Reaper validators and conformance cases | Reference runtime and VM print PASS | Medium | In progress |
| 4 | Add native C17 profile validator | Warning-clean build and negative tests under sanitizers | High | In progress |
| 5 | Add Potreby package and two-fighter roster | Manifest lists Ivan and Mora; art state is explicit | High | In progress |
| 6 | Run remote CI on exact branch head | All workflow jobs green | Medium | Predicted |
| 7 | Add atlas import/validation pipeline | Atlas size, padding, palette and bleed checks execute in CI | Low | Predicted |
| 8 | Import actual fighter and arena artwork | Source atlases, portraits and provenance are present | Low | Blocked |
| 9 | Integrate renderer, HUD, animation and golden-frame visual regression | Match screenshots and frame captures pass visual diff | Low | Predicted |
| 10 | Qualify a playable Potreby build | Reproducible match, performance, accessibility and rollback evidence | Low | Predicted |

## Known / Inferred / Unknown

- **Known:** DAK owns game-specific integration and currently has a bounded deterministic 2D simulation core. Reaper owns the policy language and provides the policy validation runtime.
- **Known:** the source standard contains 100 rules grouped into seven sections; all source rules are preserved in the Potreby package.
- **Inferred:** `apps/potreby` is the appropriate home because no standalone Potreby repository is available in the connected GitHub account.
- **Unknown:** renderer, source fighter atlases, portraits, arena artwork, move/hitbox/frame-data assets and playable match entry point.

## Delivery boundary

This increment delivers a policy/data contract, not a rendered or playable fighting game. Art and renderer work remains blocked on source assets and a real presentation pipeline. CI status is only reported after GitHub runs on this branch.
