# Potreby roadmap

## P0 — identity and content
Canonical path: `projects/potreby/` in `Ivan-VHS/DAK`. Current approved roster: Ivan, Mora and Shcherbaty (GAPJACK). Keep fighter definitions data-driven and preserve the nine canonical arenas.

## P1 — native vertical slice
Keep the C++20/X11 host buildable. Cover startup, local versus, character select, gallery, training, story rotation and deterministic tactical resolver. Gate: clean Release build, CTest 3/3 and native self-test for all three fighters.

## P2 — Reaper combat core
Run the Reaper reference runtime and validate deterministic 60 Hz simulation, frame data, hit/hurt boxes, stun, hitstop, meter/stamina, CPU difficulty, fighter passives and arcade route. Gate: Reaper acceptance tests pass, including Shcherbaty's Row Ledger and meter-steal special.

## P3 — host integration
Connect Reaper simulation to native renderer, input mapping, match clock and presentation events. Keep rendering/input as host adapters and simulation platform-neutral. Gate: replay checksum remains stable across repeated runs.

## P4 — content and visual pipeline
Replace procedural silhouettes with approved pixel-art sprite sheets; automate slicing/atlas build; finish nine arena visual sets; add hitbox/debug overlays and fixed-frame visual regressions. Preserve the black/white base, character-specific accents and Shcherbaty's chipped-tooth/mechanical-arm silhouette.

## P5 — release hardening
Persist profiles/arcade progress, add deterministic replay/save migration, input remapping, accessibility checks, performance budgets, package-boundary smoke tests and Duck/Mora launcher verification.

No additional fighters beyond the currently approved three without explicit approval. No online PvP/rollback or audio-production modules are claimed as part of this release.
