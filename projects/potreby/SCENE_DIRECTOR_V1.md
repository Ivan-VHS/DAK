# Potreby — cinematic chaos scene director v1

The new scene director belongs to the Potreby project. Its policy source is
`projects/potreby/policy/cinematic_chaos_v1.rpr`; the shared combat policy
`policy/specs/gaming/potreby.rpr` delegates scene-plan validation to it.

The DAK-owned C17 simulation remains shared-engine code:

- `src/potreby_combat.c` — match/round lifecycle, health, guard, stamina,
  combo tracking and write-back to the shared game-world transforms.
- `src/potreby_scene.c` — fixed-point scene director, seeded action sequence,
  zone interactions, prop flight/collision and deterministic hit events.
- `include/dak/game/potreby_combat.h` — public match, scene-event and prop ABI.

## Runtime behavior

Each round starts with a seeded 3–8 action chain. The two selected fighters alternate as
the active scene actor. Action types include dash, vault, slide, side switch,
zone rebound, thrown prop, lucky strike and a two-hit linked-strike burst. Combo credit is
bounded to eight links; two props and eight render cues per simulation tick
are fixed-capacity.

The same explicit seed and input stream reproduce the same fighter transforms,
damage, prop state and scene-event stream. Use
`potreby_match_init_seeded` for replay fixtures.

## Rendering boundary

The simulation emits event cues and authoritative fixed-point transforms; it
does not draw the scene. A host renderer must consume these cues for motion
trails, anticipation, hitstop, impacts, dust, camera response and prop sprites.
Until that renderer is connected to the actual game window, this work is
simulation-ready and render-contract-ready, not a finished visual game build.

The recovered 0.2.0 X11 archive remains a separate legacy executable baseline;
this new runtime does not silently modify or claim to replace that archive.
