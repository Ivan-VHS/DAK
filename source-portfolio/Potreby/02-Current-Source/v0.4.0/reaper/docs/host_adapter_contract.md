# Host adapter contract

The `.rpr` simulation is pure and deterministic. A host can call `make_world`, then call `step_world` once per logical tick (or `step_vs_cpu` for a human-vs-CPU session). The public API also exposes the independent eight-slot hop/contact mode through `new_eight_slot_round`, `begin_eight_slot_round`, and `tick_eight_slot_round`.

## Stable positional records

### Fighter

`[id, name, archetype, x, facing, hp, stamina, meter, state, state_frame, attack_button, hit_landed, combo_count, guarding, round_wins, score]`

### World

`[player1, player2, tick, timer_frames, round, phase, hitstop, stage_id, round_winner_id, player1_rounds, player2_rounds]`

### Input

`[horizontal_axis, guard_held, button_edge]`

### Move

`[button, name, startup, active, recovery, damage, hitstun, blockstun, range, stamina_cost, meter_cost, knockback, guard_break]`

## Eight-slot round records

The dedicated Reaper mode is documented in [`round_8slots.md`](round_8slots.md). Its stable records are:

- Plan: `[slots, cursor, locked]`; `slots` has exactly eight actions (`0 = Punch`, `1 = Kick`, `2 = Guard`) and `cursor` remains `0..7`.
- Body: `[id, hp, x, facing, hop_t, hop_y, radius, reach_punch, reach_kick, hit_applied]`.
- Round: `[tick, phase, touch_epsilon, p1_plan, p2_plan, p1_body, p2_body, log_hash, slots_resolved, recover_left, arena_min, arena_max, pending_p1_touch, pending_p2_touch, pending_body_touch]`.

Both plans must be validated and locked before movement begins. Call `tick_eight_slot_round` once per logical 60 Hz tick with `dt = 1/60`. `HopMove` advances both fighters; `Contact` resolves each side's own reach check from the same pre-contact snapshot; `Recover` lasts six ticks. Guard has no outgoing reach, blocks a contacting strike with two chip damage, and Guard-versus-Guard advances only on body contact. KO or eight resolved contacts ends the round. The implementation caps travel at half the remaining body clearance to prevent fighters tunnelling through one another.

## Host responsibilities

1. Sample hardware input and normalize it into the relevant input packet or eight-slot plan.
2. Call the selected simulation at 60 logical ticks per second; do not use variable `delta_time` inside combat rules.
3. Render the returned fighter states using the pixel-art/sprite pipeline.
4. Play audio/VFX cues from state transitions and confirmed contact events.
5. Persist campaign/save state outside the combat module.
6. For online play, implement rollback at the host/network layer and verify deterministic replay across the supported target matrix.

## Not claimed

The current delivery does not include a native renderer, actual sprite atlases, audio assets, online transport, rollback netcode, platform controller mapping, or a native Reaper ABI build. The eight-slot Reaper mode is a deterministic simulation module exposed by the public Reaper API; it is not yet wired into the repository's default C++20/X11 executable or a DAK renderer/input host. These are integration tasks, not silently emulated in the simulation layer.