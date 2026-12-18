# Potreby roadmap

## P0 — project identity and source of truth
Canonical path: `projects/potreby/` in `Ivan-VHS/DAK`. Closed roster: Ivan + Mora. Game label: Potreby for Duck.

## P1 — native vertical slice
Keep C++20/X11 host buildable. Cover startup, local versus, training, fighter gallery, nine arenas and deterministic tactical resolver. Gate: CTest 3/3 and GUI smoke.

## P2 — Reaper combat core
Run Reaper reference runtime, validate deterministic 60 Hz simulation, frame data, hit/hurt boxes, stun, hitstop, meter/stamina, CPU difficulty, fighter passives and arcade route. Gate: Reaper acceptance tests pass.

## P3 — host integration
Connect Reaper simulation to native renderer, input mapping, match clock and presentation events. Keep rendering/input/audio as host adapters; simulation remains platform-neutral. Gate: replay checksum is stable across repeated runs.

## P4 — content and visual pipeline
Replace procedural silhouettes with approved pixel-art sprite sheets; automate slicing/atlas build; finish nine arena visual sets; add hitbox/debug overlays and fixed-frame visual regressions.

## P5 — release hardening
Persist profiles/arcade progress, add deterministic replay/save migration, input remapping, accessibility checks, performance budgets, package-boundary smoke tests and Duck/Mora launcher verification.

Out of scope until explicitly approved: extra fighters, unverified workbook placeholder names, online PvP/rollback claims and audio-production plugin modules.
