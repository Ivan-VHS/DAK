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

1. Sample local keyboard/controller input and normalize it into the input packet.
2. Call the simulation at 60 logical ticks per second; never feed variable render `delta_time` into combat rules.
3. Render the returned fighter states using the pixel-art/sprite pipeline.
4. Play local audio/VFX cues from state transitions and confirmed contact events.
5. Persist campaign/save state locally outside the combat module.
6. Keep CPU, local two-player, training, and replay usable without a network connection.

## Offline boundary

No network transport, matchmaking, account service, remote telemetry, cloud persistence, or remote asset delivery is part of Potreby. Do not add networking to the game host. If the application is launched without network interfaces or DNS, every local mode must remain fully usable.

## Not claimed

The current delivery does not include a native Reaper renderer bridge, final sprite atlases, final animation assets, local audio assets, platform controller mapping, or a native Reaper ABI build. These remain integration tasks; they are not silently emulated in the simulation layer.
