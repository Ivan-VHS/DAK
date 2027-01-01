# Potreby — roadmap

## P0 — Canonical project identity and repository home

- [x] Fix product identity as Potreby, Duck fighting game.
- [x] Establish `projects/potreby/` as source of truth in DAK.
- [x] Lock roster to Ivan and Mora.
- [x] Keep the nine-stage arena catalog and map it into project data.
- [x] Add project manifest, README, status and source map.

## P1 — Reaper combat foundation

- [x] Stable fighter IDs, stats and separate specials for Ivan and Mora.
- [x] Deterministic 60 Hz combat world and explicit state machine.
- [x] Startup/active/recovery and hit/hurt range contact model.
- [x] Guard chip, Mora guard reflection, special startup phase evasiveness.
- [x] CPU levels and nine-stage arcade route.
- [x] Reaper acceptance tests authored for roster, movement, damage, guard, CPU and arcade.
- [ ] Run acceptance suite under the installed Reaper runtime and reconcile any runtime diagnostics.

## P2 — Host renderer and input integration

- [ ] Add fixed-step 60 Hz host scheduler around Reaper runtime.
- [ ] Normalize keyboard/gamepad events into the documented input packets.
- [ ] Bridge Reaper world snapshots and combat events into the native renderer.
- [ ] Replace the tactical 10-input/8-cell mode as the primary game mode after parity checks.
- [ ] Add pause, round transition, input buffer and controller remapping.

## P3 — Canonical pixel art and visual pipeline

- [ ] Final concept sheets / silhouettes for Ivan and Mora.
- [ ] Frame-by-frame idle, walk, guard, hit, attack, KO and win sequences.
- [ ] Signature animations for Yellow Line and Violet Shift.
- [ ] Nine arena background/parallax layers and lighting passes.
- [ ] Indexed palette registry, sprite atlas importer, naming/pivot validator.
- [ ] Debug hitbox/hurtbox overlays and visual regression capture.

## P4 — Game modes and persistence

- [ ] Training overlays for frame/state/input/hitbox diagnostics in the Reaper real-time host.
- [x] Versioned local native profile with checksum validation, atomic writes and legacy migration.
- [x] Native arcade stage unlocks and nine-stage completion flags persisted locally.
- [x] Local versus remains fully on-device; no account or remote service is required.
- [x] Last-round input replay capture, playback and final-result verification in the native tactical host.
- [ ] Reaper campaign persistence and replay parity after the real-time host is connected.
- [ ] Localization tables for RU/UA/EN.

## P5 — Release readiness

- [ ] Balance playtests and versioned tuning patches.
- [ ] Performance budget validation at 60 FPS.
- [ ] Accessible HUD/colorblind options and scalable UI.
- [ ] Sound-event integration using game events only; no audio production suite in Potreby.
- [ ] Linux/Duck package install, launcher handoff, update/uninstall checks.
- [x] Online services are excluded from the product scope; the game remains offline-first.

A roadmap item is complete only with implementation and tests/evidence; a spreadsheet row or README claim alone is not acceptance.


A checked item above refers only to the native tactical host where explicitly stated; it does not imply that the separate Reaper real-time host is already integrated.
