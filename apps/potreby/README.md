# Potreby

Potreby is the DAK fighting-game package. This increment keeps the visual rules and validation layer while removing the previous character concepts and all artwork registered for them.

## Current roster and artwork state

- The complete 100-rule source standard in `visual/standard.v1.ru.md`.
- A machine-readable baseline in `visual/profile.v1.json`: 480×270 logical canvas, integer 3× scale, 24-color fighter palette budget, 800‰ background saturation, 60 Hz logic, one key light, and a readable HUD profile.
- This folder is a separate abstract-geometry visual study. AXIS-7 and LOOM-3 are two art-direction examples only; they are not the canonical playable roster. The authoritative game roster is the 15-fighter list in `projects/potreby/data/fighters.v1.json`, with the shared forty-technique arsenal in `projects/potreby/data/arsenal.v1.json`. Public screenshots show callsigns only (`AXIS-7`, `LOOM-3`); internal roster names are not rendered.
- The first visual study is **Obelisk Drift**: five asymmetric basalt/ceramic plates orbit an empty offset axis; no head, face, limbs or torso.
- The second visual study is **Tidal Lattice**: a continuous horizontal torus-knot ribbon with three orbiting prisms; no head, face, limbs or torso.
- Original geometric SVG source art is included in `art/`; `art/lineup.v1.svg` shows the two silhouettes. These are abstract vector creature sources, not yet rasterized sprite atlases.
- Photographic portraits, skin/hair/clothing, source-photo projection and real-person likeness are prohibited.
- Reaper contracts for global style, fighter, roster, arena, HUD, animation and VFX profiles.
- Fifteen separate 64-frame pixel-art atlases in `projects/potreby/assets/fighters/` (960 frames total); each includes idle, walk, punch, kick, guard, hit reaction and signature special clips with unique per-fighter timing and palette.
- Interactive browser preview at `preview/fighter-lab.html` for inspecting all fifteen action sets.
- A native C17 validator for the measured numeric render profile, with regression coverage.
- CI checks for Reaper's reference runtime and VM, JSON profile data and native C17 tests.

## Verification

```sh
cmake -S . -B build -DDAK_BUILD_NATIVE_MORA=OFF -DDAK_ENABLE_SANITIZERS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target dak_game_visual_contract_tests --parallel
ctest --test-dir build --output-on-failure -R dak-game-visual-contract
python -m unittest tests.test_potreby_visual_profile -v
```

With the pinned Reaper checkout initialized, also run:

```sh
PYTHONPATH=projects/reaper python -m reaper --check policy/specs/gaming/potreby_visual_standard.rpr
PYTHONPATH=projects/reaper python -m reaper --check policy/tests/potreby_visual_standard_v1.rpr
PYTHONPATH=projects/reaper python -m reaper policy/tests/potreby_visual_standard_v1.rpr
PYTHONPATH=projects/reaper python -m reaper --engine vm policy/tests/potreby_visual_standard_v1.rpr
```

Both Reaper executions must print `POTREBY_VISUAL_STANDARD_V1:PASS`.

## Delivery boundary

DAK currently has a bounded deterministic 2D simulation core and source sprite-atlas assets, not a finished native fighting-game renderer. The 15 SVG atlases now contain 64 frames each across seven clips and are validated by atlas-structure tests; the browser lab previews all clips. The packaged native render loop still does not consume these atlas pages or synchronize clips with live combat state. Native playback, golden screenshots, frame-by-frame visual diffs and real-match qualification remain separate gates.

## Playable match host

The browser host at `preview/playable-arena.html` turns the fifteen canonical atlas assets into a playable match surface. It supports fifteen selectable fighters, nine arena themes, one-player versus CPU and local two-player modes, a fixed 60 Hz browser loop, round timer, hit/block resolution, light/heavy/signature attacks, meter, combo tracking, hitstop, bounded impact effects, best-of-three rounds, pause/restart, touch controls and a hitbox debug overlay.

Run it from the repository root with `python3 -m http.server 8000`, then open `/apps/potreby/preview/playable-arena.html`.

The Obelisk Drift and Tidal Lattice art studies are carried into distant arena geometry and special-effect motifs. They remain concept modules, not additional character slots; the playable roster stays exactly fifteen.

This browser host is a first playable presentation path, not a claim of C17 parity. Its JavaScript match loop is separate from the deterministic native C17 combat library. The next integration gate is a shared C17/WebAssembly host adapter so the browser renderer and native DAK renderer consume the same authoritative snapshots and frame data. Native atlas playback, golden gameplay screenshots and frame-by-frame visual diffs remain required before release.

The playable host now loads the shared forty-technique catalogue and validates exact 40/40 inheritance for every member of the fifteen-fighter roster. Its in-game archive lists each technique's family and the selected fighter's individual mastery. Event hooks use those mastery values during attack startup, defensive windows, blocks, hit confirmation, whiff conversion and passive meter gain, with per-technique cooldowns and bounded effects.

Move timing and impact values are pulled from each fighter's own `moves` array: startup, active and recovery frames, damage, hitstun, blockstun, hitstop, chip percentage, pushback and hitbox dimensions. This keeps the browser host on the same authored fighter data as the C17 project, although the JavaScript combat step remains an independent host implementation until the shared C17/WebAssembly bridge is delivered.

The setup flow also includes a 15-card portrait roster gallery with explicit P1 and P2/CPU slot selection, a live arena preview and responsive touch layout. Fighter portraits share the source atlases; all sounds are generated locally through WebAudio oscillators and can be switched off.

The combat contact test now intersects each move's authored 2D hitbox with the opposing fighter's hurtbox. Both guard intents are prepared before the frame simulation, and round results are adjudicated after both fighter updates so committed simultaneous attacks can trade. Restart resets round-level transient effects and hitstop.
