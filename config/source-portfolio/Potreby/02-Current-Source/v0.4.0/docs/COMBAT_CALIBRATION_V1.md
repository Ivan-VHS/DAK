# Potreby combat calibration v1

## Simulation contract

The gameplay clock remains an integer 60 Hz clock. All combat timing and tuning values are authored as integer logical ticks or arena units. Rendering cadence, display refresh and audio sample-rate never feed back into simulation decisions.

## Frame and contact model

`potreby_combat_calibration.rpr` supplies a versioned frame-modifier profile, a shared startup/active/recovery timeline, dynamic bounded target-range extension and a legacy hitbox hook. Combo and meter recovery bonuses are capped at a 940-permille multiplier; low stamina can raise recovery time to 1030 permille. The old move table remains authoritative for each move's base startup, active, recovery, damage and reach. Modifiers affect recovery only; startup and active hit frames stay authored and stable.

The host-facing body-segment rows describe head, torso, legs and the current striking/guarding limb for hitbox visualization and later per-segment collision work. They do not silently replace the existing deterministic point/range contact rule.

## Feel and feedback

- Late-recovery micro-cancel windows are capped at two simulation ticks and fail closed below the stamina floor.
- Hitstop is a simulation-tick value with separate guard, light, heavy and special ranges.
- Style/hype damage scaling is integer permille and capped at 1.044x.
- Launch vector and apex elevation are deterministic presentation metadata; a host may animate them without making display timing authoritative.
- Impact-waveform profile IDs map to VentuSample's offline impact classes: 1 Light, 2 Heavy, 3 Special, 4 Guard. WallSplat is a VentuSample-side asset profile and is not produced by the current Potreby move contract.

## Integration boundary

This module is an opt-in, deterministic calibration library. It does not modify `step_world`, collision ordering, the canonical world row, replay checksums or the native C++ host by itself. The acceptance test validates the helper contracts; wiring the feedback helpers into the active simulation remains a separate reviewed change requiring Reaper runtime acceptance.

## AI and replay

The heuristic combo director emits a bounded candidate sequence from distance, combo state, meter, difficulty and special cost. It is a deterministic rule system, not a trained agent. The replay dump v1 envelope records version and commit provenance around existing replay-v1 headers/frames. Filesystem persistence remains a host responsibility; the Reaper module validates order and schema shape.

## Audio boundary

Potreby emits logical impact profile metadata only. VentuSample owns waveform generation, PCM, DSP, mastering and output-device integration. DAK hosts may map a profile to a registered asset ID and enqueue it through their existing audio event API; Potreby must not invent host asset IDs or open audio devices.

## Acceptance

Run `python -m reaper --check` for the engine, AI, calibration and replay-dump modules, then execute `test_combat_calibration.rpr`, `test_replay.rpr`, `test_match_bo3.rpr` and the existing round acceptance test. CMake/CTest separately validates the native host. Do not treat parser checks as a substitute for runtime acceptance.
