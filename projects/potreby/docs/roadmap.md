# Potreby roadmap 0.6.0

## P0 — identity and content

Keep the approved roster at 15 fighters (14 named Library fighters at IDs 1–14 and Shcherbaty/GAPJACK at ID 15), plus the nine canonical arenas. Unnamed selection-board portraits do not become fighters without provenance and approval.

## P1 — live tactical native host (implemented in 0.6.0 source)

- Eight mandatory action cells, each with Attack, Maneuver or Mobile Guard.
- Continuous frame-loop movement, footwork, spacing, approach and retreat.
- Range-aware attacks and whiff resolution.
- Threat-based evasion, counter windows, mobile guard and close-range feints against guard.
- Context-sensitive CPU behaviour, meter economy and fighter-specific signatures.
- Dynamic attack/evasion/guard poses and existing arena VFX.

Gate: clean Release build, CTest and self-test on the 0.6.0 editable source tree.

## P2 — Reaper combat core

Run the Reaper reference runtime and validate deterministic 60 Hz simulation, frame data, hit/hurt boxes, stun, hitstop, meter/stamina, CPU difficulty, fighter passives and arcade route. Gate: Reaper acceptance tests pass, including Shcherbaty's Row Ledger and meter-steal special.

## P3 — host authority integration

Connect Reaper's authoritative 60 Hz simulation and presentation events to native input mapping, match clock, action-cell rules, shared animation ABI and DAK sprite packet builder. The native host and standalone Reaper paths are separate today. Gate: fixed-seed simulation/replay checksums match end-to-end and tests cover input loss, pause, hitstop and frame pacing.

## P4 — content and visual pipeline

Replace procedural silhouettes with approved full-body pixel-art sprite sheets; add deterministic atlas slicing/packing with edge extrusion and premultiplied-alpha conversion; connect immutable animation clips to the actual X11/GPU render loop; add bounded asset streaming, hitbox/debug overlays and fixed-frame visual regressions.

## P5 — release hardening

Persist profiles/arcade progress, add deterministic replay/save migration, input remapping, accessibility checks, p50/p95/p99 performance budgets, package-boundary smoke tests and Duck/Mora launcher verification.

No fighters beyond the approved 15 without explicit approval. No online PvP/rollback or audio-production modules are claimed as part of this release.
