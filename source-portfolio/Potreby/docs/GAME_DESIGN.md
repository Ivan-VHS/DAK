# Potreby — reference combat-runtime notes

> **Scope:** this document describes the retained root-level headless C++ runtime/replay research foundation. It is not the active playable game loop. The default game target is the tactical native host in `02-Current-Source/v0.4.0/`; see the root README and that directory's README.

## Positioning

Potreby is a standalone fighting-game project for DAK. The selected native game branch implements the tactical ten-input / eight-cell duel. The fixed-step Reaper and root-level headless simulation notes below are preserved engineering references and must not be mistaken for the active gameplay model.

## Reference headless combat model

- Simulation: 60 fixed ticks per second.
- Coordinates: Q24.8 fixed-point world units (256 raw values per unit).
- Default health: 1000 units per fighter.
- Basic attack: 5 startup ticks, 2 active ticks, 10 recovery ticks.
- Basic attack damage: 80.
- Hitstun: 12 ticks; blockstun: 7 ticks; hit-stop: 4 following ticks.
- Hit and hurt geometry: axis-aligned rectangles; pushboxes keep fighters from occupying the same horizontal space.
- Input: normalized per tick; opposing directions cancel and block takes priority over attack.

These values belong to the reference runtime, not the active tactical host's balance table.

## Deterministic constraints

The renderer does not own combat time. Presentation consumes snapshots and cannot mutate the authoritative world. Replay v1 records normalized tick input, initialization parameters, PRNG version/seed and state hashes. Any replay format or simulation-rule incompatibility requires explicit versioning.

## Not part of the active native host

- the separate real-time Reaper simulation;
- the headless root-level fixed-step runtime and replay CLI;
- a native DAK graphics/input/audio adapter;
- a production WAV/device backend;
- network PvP, rollback, replay integration in the tactical host, and final sprite animation data.

The active host remains the tactical 10-input / 8-cell game documented in `02-Current-Source/v0.4.0/README.md`.
