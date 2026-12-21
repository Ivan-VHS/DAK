# Potreby roadmap

## P0 — identity and content
Canonical path: `projects/potreby/` in `Ivan-VHS/DAK`. Current approved roster: 15 fighters (the 14 named Library fighters at IDs 1–14 and Shcherbaty/GAPJACK at ID 15). Preserve the stable IDs and nine canonical arenas; unnamed selection-board portraits do not become fighters without provenance and approval.

## P1 — native vertical slice
Keep the C++20/X11 host buildable. Cover startup, local versus, character select, gallery, training, story rotation and deterministic tactical resolver. Gate: clean Release build, all native tests and self-test for all 15 fighters.

## P2 — Reaper combat core
Run the Reaper reference runtime and validate deterministic 60 Hz simulation, frame data, hit/hurt boxes, stun, hitstop, meter/stamina, CPU difficulty, fighter passives and arcade route. Gate: Reaper acceptance tests pass, including Shcherbaty's Row Ledger and meter-steal special.

## P3 — host integration
Connect Reaper's authoritative 60 Hz simulation and presentation events to input mapping, match clock, the shared animation ABI and the DAK live-sprite packet builder. Keep combat/hitbox authority platform-neutral; the native host owns GPU resources and display. Gate: repeated simulation/replay checksums match, and fixed-seed screenshots prove correct layer/depth order, no alpha fringes, stable pivots and no atlas bleed on supported GPU tiers.

## P4 — content and visual pipeline
Replace procedural silhouettes with approved pixel-art sprite sheets; add deterministic atlas slicing/packing with edge extrusion and premultiplied-alpha conversion; generate mip-safe pages from isolated, edge-dilated frames; force nearest sampling for pixel art and texel-centre UVs for linear sampling. Finish nine arena visual sets; add hitbox/debug overlays and fixed-frame visual regressions. Preserve the black/white base, character-specific accents and Shcherbaty's chipped-tooth/mechanical-arm silhouette.

## P5 — release hardening
Persist profiles/arcade progress, add deterministic replay/save migration, input remapping, accessibility checks, performance budgets, package-boundary smoke tests and Duck/Mora launcher verification.

No fighters beyond the approved 15 without explicit approval. No online PvP/rollback or audio-production modules are claimed as part of this release.
