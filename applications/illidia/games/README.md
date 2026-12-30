# Illidia Arcade 2027

Three deterministic, local-first, one-button games for DAK OS / Illidia.

| Game | Core loop | One-button action |
|---|---|---|
| ORBITAL RAGE | Circular space survival shooter | Fire a radial pulse from the auto-orbiting ship |
| NEON OVERDRIVE | Endless three-lane racing | Move one lane clockwise; speed is automatic |
| CIRKUS ZERO | Circus gravity platformer | Invert gravity to cross ropes and avoid alternating hazards |

## Source layout

- `arcade_common.rpr` — fixed-step, input-edge and semantic scene helpers.
- `orbital_rage.rpr` — radial shooter state machine and scene.
- `neon_overdrive.rpr` — endless racer state machine and scene.
- `cirkus_zero.rpr` — gravity platformer state machine and scene.
- `illidia_arcade.rpr` — three-game catalogue and runtime report.

## Run checks

From the DAK repository root, after installing the Reaper reference runtime:

```sh
python -m reaper --check applications/illidia/games/illidia_arcade.rpr
python -m reaper tests/illidia_arcade_trio.rpr
python -m reaper --engine vm tests/illidia_arcade_trio.rpr
```

Gameplay rules, state transitions, fixed 60 Hz ticks and semantic scene construction are authored in `.rpr`. Scenes use Reaper's `ui/2027/frameworks/graphics_minimums.rpr` contract. `gm_scene_packet` intentionally reports `native_host_adapter_required`: a native Illidia host must still provide the window/surface, fixed-tick scheduler, one-button input dispatch, asset loading and renderer. A semantic scene packet is not itself a rendered frame, and this source pack does not claim that a GPU backend is already qualified.

The renderer target is 1600×900 logical pixels (16:9) with semantic glass, graphite, white and DAK yellow roles. Native host presentation must preserve DPI scaling, keyboard activation, visible focus, accessibility metadata and reduced-motion settings.
