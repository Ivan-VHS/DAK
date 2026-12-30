# Potreby — roadmap

## P0 — Canonical project identity and repository home

- [x] Fix product identity as Potreby, Duck fighting game.
- [x] Establish `projects/potreby/` as source of truth in DAK.
- [x] Expand the named roster to 14 fighters using approved character artwork; keep eight original names and add six explicitly named expansion fighters.
- [x] Keep the nine-stage arena catalog and map it into project data.
- [x] Add project manifest, README, status and source map.

## P1 — Reaper combat foundation

- [x] Stable fighter IDs, baseline stats and unique signature routes for all 14 named fighters; retain Ivan and Mora signature passives.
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

- [x] Archive all eight Potreby source compositions, keep the PONDL crossover separate, and assemble a 14-portrait atlas.
- [ ] Approve full-body turnaround sheets and animation silhouettes for all 14 fighters.
- [ ] Frame-by-frame idle, walk, guard, hit, attack, KO and win sequences for all 14 fighters.
- [ ] Signature animations for all 14 unique special routes, including Yellow Line and Violet Shift.
- [ ] Nine arena background/parallax layers and lighting passes.
- [x] First indexed portrait atlas, stable 64×64 atlas coordinates and fighter-art source manifest.
- [ ] Full animation atlas importer, naming/pivot validator and palette QA.
- [ ] Debug hitbox/hurtbox overlays and visual regression capture.

## P4 — Game modes and persistence

- [ ] Training overlays for frame/state/input/hitbox diagnostics.
- [ ] Nine-stage arcade progression backed by a versioned save schema.
- [ ] Local versus with match settings and rematch flow.
- [ ] Replay capture/replay determinism checks.
- [ ] Localization tables for RU/UA/EN.

## P5 — Release readiness

- [ ] Balance playtests and versioned tuning patches.
- [ ] Performance budget validation at 60 FPS.
- [ ] Accessible HUD/colorblind options and scalable UI.
- [ ] Sound-event integration using game events only; no audio production suite in Potreby.
- [ ] Linux/Duck package install, launcher handoff, update/uninstall checks.
- [ ] Optional online PvP/rollback only after deterministic local parity and security model.

A roadmap item is complete only with implementation and tests/evidence; a spreadsheet row or README claim alone is not acceptance.
