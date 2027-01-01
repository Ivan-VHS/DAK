# Rift Warden — Reaper-only gameplay slice for DAK

**Product:** Rift Warden  
**Host platform:** DAK / Illidia  
**Game-rule language:** Reaper (`.rpr`) only  
**Status:** gameplay rules and conformance source authored; host presentation and release qualification remain open.

## Implemented gameplay slice

- Deterministic 60 Hz simulation with a three-frame bounded input buffer and generation-safe DAK host-command envelopes.
- Player anchor at the arena origin and an eight-point integer Q16.16 orbit for the Warden.
- Tether charging, Solid/Echo phase shifting, Pulse Vault, resonance shielding, heat/overheat and shared score/combo.
- Parry timing from the supplied prototype: Perfect 0–110 ms, Normal 111–240 ms, Late 241–360 ms, Miss after 360 ms.
- Four boss phases: Examination, Fracture, LastWarden and Verdict, with 75%, 40% and 15% health thresholds.
- Four deterministic boss attack patterns and a six-hit phase-accurate victory condition.
- A bounded render-state envelope and a transform batch admitted through DAK's existing `dak.game-engine-command.v1` policy.

## Gameplay loop

1. Hold Tether to charge the line; charge is capped and contributes bounded heat.
2. Read the Warden's Solid/Echo layer and shift at the 60-tick phase boundary.
3. Parry the Warden's 45-tick attack cadence. Perfect and normal parries build resonance; a late parry halves the incoming strike.
4. Fire Pulse Vault only during the 20–39 tick exposure aperture while player and Warden layers match.
5. Land six phase-accurate strikes. Phase damage scales with the four boss phases; only confirmed strikes advance the combo.

The simulation uses integer tick and fixed-point decisions. Render cadence cannot change attack order or damage arithmetic.

## Reconciliation with the uploaded archive

The uploaded ZIP is a MOST prototype, not a Reaper project. Its executable modules and tests were rewritten rather than renamed. The anchored-player concept, deterministic timing, parry windows, four phase names and health thresholds are preserved. The current DAK catalogue's orbital-duel direction contributes tether charge, phase shift, resonance and the six-hit win condition.

The archive's C header, HLSL shader and claims of GPU particles, HRTF mixing and a production 3D camera are not treated as working implementations. The current tracked DAK runtime is a partial user-space 2D engine; this slice therefore exposes a 2D orbit in Q16.16 and a renderer-neutral state packet.

## Ownership boundaries

| Concern | Owner | Boundary |
|---|---|---|
| Combat rules, timing, boss phases and deterministic decisions | Reaper | Pure `.rpr` source; no ambient OS effects |
| Entity lifecycle, fixed-step host, input delivery and surfaces | DAK | Host revalidates handles, capabilities and sequence numbers |
| Audio generation, DSP and device output | VentuSample | Game emits cue intent only |
| Reusable engine runtime and reference renderer | HopeYouRise | Optional engine bridge; no engine implementation copied into game |
| Hardware scheduling and driver certification | Pytyliki / OPlague | Evidence and host mechanisms remain outside gameplay policy |
| Packaging and release evidence | Builder-UPT / SAM | Build receipts and gated release state |

## Current limitations

The tracked DAK architecture marks the game runtime as partial and rendering as plan-only. This source does not open a window, load assets, call a GPU, generate audio, or certify a physical device. The manifest deliberately keeps `launchable: false` until an approved host route, visual assets, Reaper execution, native presentation and target qualification have evidence.

## Verification

Run from a DAK checkout with the matching Reaper runtime:

```sh
python -m reaper --check src/applications/illidia/games/rift_warden.rpr
python -m reaper tests/rift_warden_game.rpr
```

A local static delimiter/keyword check and an independent six-hit arithmetic simulation were performed while authoring. The Reaper CLI is not installed in the authoring container, so the Reaper VM/CI result remains pending.