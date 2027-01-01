# Potreby

Potreby is the DAK fighting-game package. This increment adds the 100-rule visual standard and a validation layer built around Reaper policy and a native DAK C17 contract.

## Included

- The complete 100-rule source standard in `visual/standard.v1.ru.md`.
- A machine-readable baseline in `visual/profile.v1.json`: 480×270 logical canvas, integer 3× scale, 24-color fighter palette budget, 800‰ background saturation, 60 Hz logic, one key light, and a readable HUD profile.
- A roster containing only Ivan and Mora, redesigned as fully nonhuman entities. Public screenshots show callsigns only (`AXIS-7`, `LOOM-3`); internal roster names are not rendered.
- Ivan is **Obelisk Drift**: five asymmetric basalt/ceramic plates orbit an empty offset axis; no head, face, limbs or torso.
- Mora is **Tidal Lattice**: a continuous horizontal torus-knot ribbon with three orbiting prisms; no head, face, limbs or torso.
- Original geometric SVG source art is included in `art/`; `art/lineup.v1.svg` shows the two silhouettes. These are abstract vector creature sources, not yet rasterized sprite atlases.
- Photographic portraits, skin/hair/clothing, source-photo projection and real-person likeness are prohibited.
- Reaper contracts for global style, fighter, roster, arena, HUD, animation and VFX profiles.
- A native C17 validator for the measured numeric render profile, with regression coverage.
- CI checks for Reaper's reference runtime and VM, JSON profile data and native C17 tests.

## Sprite asset pipeline

The source contract is `visual/sprite-source.v1.json`. It targets only the current
two-fighter roster and the `root-center` pivot policy in `visual/profile.v1.json`.
The active manifest currently has no approved source atlas, so the importer emits
a blocked report with zero frames. It never reuses retired concepts, creates
placeholder bodies, or infers animation from a static sheet.

When approved source art is registered, the pipeline segments frame rectangles,
validates per-frame 60 Hz durations, pivots, hitboxes and hurtboxes, exports
premultiplied RGBA frames, and deterministically packs 2048 px atlas pages with
three-pixel padding/extrusion. The required clip set is idle, walk, punch, kick,
block, hit, fall and special.

Run the pipeline from the repository root:

```sh
python -m pip install -r apps/potreby/tools/requirements-sprites.txt
python apps/potreby/tools/build_sprite_assets.py --output build/potreby-sprite-pipeline
```

The strict release gate remains blocked until approved source artwork, authored
animation, golden-frame visual regression, and rights/art-direction review pass.

The shared DAK engine exposes `dak_game_render_build_frame` for deterministic CPU
instance and batch preparation. The current app-level Potreby package still has no
production X11 presentation host wired to that API; the renderer backend remains a
separate integration gate. The legacy `projects/potreby` host and its retired art
are not implicitly bound to this app.

## Verification

```sh
cmake -S . -B build -DDAK_BUILD_NATIVE_MORA=OFF -DDAK_ENABLE_SANITIZERS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target dak_game_visual_contract_tests --parallel
ctest --test-dir build --output-on-failure -R dak-game-visual-contract
```

With the pinned Reaper checkout initialized:

```sh
PYTHONPATH=projects/reaper python -m reaper --check policy/specs/gaming/potreby_visual_standard.rpr
PYTHONPATH=projects/reaper python -m reaper --check policy/tests/potreby_visual_standard_v1.rpr
PYTHONPATH=projects/reaper python -m reaper policy/tests/potreby_visual_standard_v1.rpr
PYTHONPATH=projects/reaper python -m reaper --engine vm policy/tests/potreby_visual_standard_v1.rpr
```

Both Reaper executions must print `POTREBY_VISUAL_STANDARD_V1:PASS`.

## Delivery boundary

DAK currently has a bounded deterministic 2D simulation core, not a finished fighting-game renderer or sprite/animation asset pipeline. This integration validates style declarations and numeric metadata; it does not yet create raster sprite atlases, arenas, animation frames, a HUD renderer, hitboxes, move data or a playable match. The two original vector creature sources are present, but the renderer and atlas pipeline are still not integrated. Pixel-level checks, atlas import/build, golden frames, visual diffs and real-match qualification remain later stages.
