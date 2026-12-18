# Potreby combat rules v1

## Simulation and commands

- One authoritative simulation step is exactly one frame at 60 Hz.
- Input samples are monotonic per player. Only rising attack-button edges enqueue an attack; special has priority over heavy, heavy over light when pressed together.
- The input queue is fixed at 16 entries. A buffered attack expires after 12 simulation frames. Direction and guard are held-state inputs.
- No per-frame heap allocation is required by the combat core.

## Fighter states

| State | Meaning | Exit |
|---|---|---|
| Idle | Movement, guard and buffered move selection are allowed | Accepted attack enters Startup |
| Startup | Attack is committed but has no active hitbox | Startup frame count is exhausted |
| Active | The move's hitbox is tested against the opponent's hurtbox | Active frame count is exhausted or the move has hit |
| Recovery | No new attack can start | Recovery frame count is exhausted |
| Hitstun | Fighter cannot act after an unblocked hit | Hitstun frame count is exhausted |
| Blockstun | Fighter cannot act after guarding a hit | Blockstun frame count is exhausted |
| KO | Health reached zero | Round transition |

## Collision layers

- **Hurtbox** determines whether a fighter can be hit.
- **Hitbox** exists only during Active frames and is mirrored around the fighter origin when facing left.
- **Pushbox** separates fighters horizontally and prevents their bodies from occupying the same space.
- Active hit results are calculated from one pre-hit snapshot, so simultaneous active moves can trade.

## Damage and round rules

- Base move damage is scaled by 10 percentage points for each prior hit in the current combo, down to a 50% floor.
- Guarded hits apply the move's chip percentage. Chip damage is nonlethal in v1.
- Hitstop freezes the simulation frame and round timer for the configured number of steps.
- The round ends on KO or Time Over. Time Over awards the round to the fighter with more health; equal health is a draw. A double KO is a draw.
- The match is best-of-three (first to two round wins).

## Frame data baseline

The canonical executable profiles are in `src/combat.c`; `data/fighters.v1.json` is the validated mod-kit mirror. `tests.test_potreby_roster` checks schema validity and verifies that the JSON values match the compiled defaults.

| Fighter | Move | Startup | Active | Recovery | Damage |
|---|---|---:|---:|---:|---:|
| Ivan | Light | 4 | 2 | 11 | 60 |
| Ivan | Heavy | 9 | 3 | 20 | 115 |
| Ivan | Special | 14 | 4 | 28 | 170 |
| Mora | Light | 3 | 2 | 12 | 55 |
| Mora | Heavy | 7 | 3 | 21 | 100 |
| Mora | Special | 12 | 4 | 27 | 160 |

These are provisional v1 balance values. The implementation provides the data and deterministic rules, not matchup certification or visual timing evidence from a final sprite atlas.
