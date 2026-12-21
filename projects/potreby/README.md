# Potreby

Potreby is the fighting game for Duck. Its canonical repository location is `projects/potreby/` in `Ivan-VHS/DAK`.

## Roster

The intended playable roster contains exactly two fighters:

- **Ivan** — fighter ID `1`.
- **Mora** — fighter ID `2`.

Do not add selectable fighters, guest characters or placeholder roster entries without an explicit roster change.

## Architecture

- `simulation/` — Reaper policy and deterministic round orchestration.
- `native/` — small C implementation anchors for bounded, host-callable mechanisms.
- `include/` — stable project-owned native interfaces.
- `tests/` — regression and Reaper contract tests.
- `schemas/` and `data/` — versioned round profiles and tuning data.
- `docs/` — gameplay, simulation, rendering and balance contracts.

Potreby reuses the DAK game engine's fixed-step simulation, Q16.16 transforms, monotonic input queue, render snapshots and state digest. The renderer is a host-side consumer of snapshots and presentation cues; it never decides collision, hit confirmation or combat outcomes.

## Current implementation slice

The first quasi-random round slice provides:

- stable per-round seed derivation;
- a portable Park–Miller 48271 deterministic stream;
- bounded unbiased draws and integer-weighted candidate selection;
- Reaper policy predicates for phrase length, bonus tails, Opening Event eligibility, telegraph readability and arena-object legality;
- C regression tests and a dedicated CMake target.

The complete action catalogue, character move data, arena collision geometry, host presentation adapter and full combat replay are follow-on integration work. Their absence is not represented as implemented.

## Canonical design rules

See [Quasi-Random Round Director v1](docs/QUASI_RANDOM_ROUND_V1.md) and the machine-readable [round profile](data/round-profile.v1.json). The visual implementation must also comply with the Potreby 100-rule visual standard: consistent proportions and pixel grid, indexed palettes and contrast, coherent lighting and shadows, deterministic animation/frame data, a readable VFX hierarchy and HUD, isolated fighter data, debug overlays, atlas-build automation and visual regression checks.
