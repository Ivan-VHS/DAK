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
