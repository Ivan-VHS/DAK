# Host adapter contract

The `.rpr` simulation is pure and deterministic. A host can call `make_world`, then call `step_world` once per logical tick (or `step_vs_cpu` for a human-vs-CPU session).

## Stable positional records

### Fighter

`[id, name, archetype, x, facing, hp, stamina, meter, state, state_frame, attack_button, hit_landed, combo_count, guarding, round_wins, score]`

### World

`[player1, player2, tick, timer_frames, round, phase, hitstop, stage_id, round_winner_id, player1_rounds, player2_rounds]`

### Input

`[horizontal_axis, guard_held, button_edge]`

### Move

`[button, name, startup, active, recovery, damage, hitstun, blockstun, range, stamina_cost, meter_cost, knockback, guard_break]`

## Host responsibilities

1. Sample hardware input and normalize it into the input packet.
2. Call the simulation at 60 logical ticks per second; do not use variable `delta_time` inside combat rules.
3. Render the returned fighter states using the pixel-art/sprite pipeline.
4. Play audio/VFX cues from state transitions and confirmed contact events.
5. Persist campaign/save state outside the combat module.
6. For online play, implement rollback at the host/network layer and verify deterministic replay across the supported target matrix.

## Not claimed

The current delivery does not include a native renderer, actual sprite atlases, audio assets, online transport, rollback netcode, platform controller mapping, or a native Reaper ABI build. These are integration tasks, not silently emulated in the simulation layer.


## Deterministic simulation ABI v1

The authoritative world row now has twelve fields:

`[player1, player2, tick, timer_frames, round, phase, hitstop_frames, stage_id,
round_winner_id, player1_rounds, player2_rounds, prng_state]`

The versioned flat snapshot is a fixed-order vector of 38 signed 32-bit numeric
fields: ten world fields, then fourteen numeric fields for each fighter. State
strings map to stable enum values, booleans to 0/1, and the PRNG u32 is stored as
signed two's-complement. The host owns the binary POD serializer and ABI handshake.
The state hash is a desync fingerprint, not a cryptographic signature.

The simulation advances exactly once per 60 Hz tick. Hitstop is decremented only
by simulation ticks; it freezes fighter and round-timer progression but not the
logical tick or deterministic PRNG. KO/match transitions remain authoritative.

## Rollback, replay and time domains

The Reaper layer validates resolved input packets separately from timestamped raw
device samples. It provides RTT+jitter-based rollback sizing, a bounded snapshot
ring, versioned input-log replay containers and dirty-field deltas checked against
both base and reconstructed hashes. A measured window above the 32-frame budget is
reported as over-budget rather than silently truncated.

Audio cue sample positions are derived from the same 60 Hz tick domain. Render
interpolation is fixed-point and presentation-only; it is never written back into
authoritative simulation state.

## Mod-kits

JSON/CSV parsing, payload hashing, signature verification and file access are host
services. Reaper validates the decoded versioned manifest, payload/texture budgets,
simulation ABI, namespace, override denylists, dependencies and deterministic
(priority, id) composition order. Runtime lookup tables must be immutable and may
be swapped only at a tick boundary; hot reload is restricted to training mode.

## Native integration boundary

These Reaper contracts do not implement sockets, platform HID polling, PnP/driver
probing, GPU command submission, asset streaming or DSP callbacks. Those are native
host responsibilities. The current C++20/X11 game host and the Reaper 60 Hz ruleset
remain separate executions until a versioned native authority adapter is built and
qualified. No online rollback, GPU renderer or production audio engine is claimed
complete by adding these policy/source contracts.
