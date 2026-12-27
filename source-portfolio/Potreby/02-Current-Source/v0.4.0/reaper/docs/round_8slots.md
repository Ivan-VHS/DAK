# Potreby — eight-slot hop/contact round (Reaper)

**Source:** `reaper/source/potreby_round_8slots.rpr`  
**Acceptance:** `reaper/tests/test_potreby_round_8slots.rpr`  
**Demo:** `reaper/source/potreby_round_8slots_demo.rpr`

This is a deterministic Reaper gameplay module for Potreby. Each fighter locks
an eight-cell plan containing only `Punch`, `Kick`, or `Guard`. Both fighters
advance toward contact while hopping. The resolver applies damage only after
that attacker's own reach check succeeds against the opponent's hurt area.

## Rules

| Rule | Value |
|---|---:|
| Planned actions per fighter | 8 |
| Simulation cadence | 60 Hz |
| Punch damage | 10 |
| Kick damage | 15 |
| Guard chip damage | 2 |
| Contact epsilon | 2.0 units |
| Movement speed | 135 units/s per fighter |
| Hop | `abs(sin(hop_t)) * 18` units |
| Maximum vertical difference | 22 units |
| Separation after contact | 28 units per fighter |
| Recovery | 6 logical ticks |

A `Guard` slot has no attack reach. It blocks a contacting Punch or Kick and
still receives two points of chip damage. Guard-versus-Guard advances only
when the body radii actually touch. When only one attack reach connects, only
that strike is resolved; the out-of-range opponent does not receive a free hit.

## Stable records

- Plan: `[slots, cursor, locked]`; cursor is always `0..7`.
- Fighter: `[id, hp, x, facing, hop_t, hop_y, radius, reach_punch, reach_kick, hit_applied]`.
- Round: `[tick, phase, touch_epsilon, p1_plan, p2_plan, p1_body, p2_body, log_hash, slots_resolved, recover_left, arena_min, arena_max, pending_p1_touch, pending_p2_touch, pending_body_touch]`.

`slots_resolved` is `0..8`; the plan cursor never becomes 8. The terminal
round retains cursor 7 after the eighth contact.

## Host calls

```rpr
import "potreby_round_8slots.rpr" as round8

make p1 := round8["make_fighter_body"](1, 100, 350.0, 20.0, 24.0, 40.0)
make p2 := round8["make_fighter_body"](2, 100, 650.0, 20.0, 24.0, 40.0)
make draft := round8["make_round_state"](p1, p2, 2.0)
vary round := round8["start_round"](draft,
    [0, 1, 2, 0, 1, 2, 0, 1],
    [2, 0, 1, 2, 0, 1, 2, 0])

loop while round[1] != "RoundEnd" {
    change round := round8["step_round"](round, 1.0 / 60.0)
}
```

Call `step_round` once per logical tick with `dt = 1/60`. The module rejects a
larger delta rather than allowing variable-frame tunnelling. It returns the
same state during `Drafting` and after `RoundEnd`.

## Phase lifecycle

`Drafting` accepts no simulation progress until `start_round` validates and
locks both eight-action plans. `HopMove` advances both fighters and updates
their hop arcs. A detected body or attack contact is latched into `Contact`.
The following logical tick resolves the simultaneous exchange exactly once.
Non-terminal contacts enter `Recover` for six ticks, then clear `hit_applied`
and return to `HopMove`. KO or eight resolved contacts end the round.

The rolling `log_hash` is a deterministic 32-bit state digest for replay
diagnostics. It is not a cryptographic integrity or anti-cheat primitive.

## Verification

Run the acceptance source with the project's pinned Reaper v1 reference
runtime:

```sh
reaper run reaper/tests/test_potreby_round_8slots.rpr
reaper run reaper/source/potreby_round_8slots_demo.rpr
```

The Reaper scripts are a policy/simulation module, not a claim that the
repository's default C++20/X11 target or DAK host has already wired this mode
into its renderer, input stack, or release package.