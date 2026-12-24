# Potreby

Potreby is the DAK fighting-game package. This increment keeps the visual rules and validation layer while removing the previous character concepts and all artwork registered for them.

## Current roster and artwork state

- The roster retains Ivan and Mora as ordinary fighter identities.
- Neither fighter has a special alias or a concept-art binding.
- The app-level art registry contains no fighter artwork. Production sprites, animation frames, and atlases remain pending approval.
- Fighter visuals must be complete illustrated forms with clean silhouettes and transparent sprite bounds. Flat colored rectangles, primitive stand-ins, and placeholder bodies are not acceptable production assets.
- The visual profile sets palette, scale, lighting, animation, HUD, and rendering requirements without prescribing a specific fighter body plan.

## Visual and policy checks

The complete 100-rule source standard remains in `visual/standard.v1.ru.md`. The machine-readable baseline in `visual/profile.v1.json` defines a 480×270 logical canvas, integer 3× scale, a 24-color fighter palette budget, 800‰ background saturation, 60 Hz logic, one key light, and readable HUD constraints.

Reaper contracts validate the general fighter, roster, arena, HUD, animation, and VFX profiles. The native C17 contract validates numeric renderer metadata only.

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

DAK currently has a bounded deterministic 2D simulation core, not a finished fighting-game renderer or a production sprite pipeline. This integration validates style declarations and numeric metadata; it does not claim final fighter atlases, animation frames, arena art, a HUD renderer, or a fully qualified playable release. The native renderer and approved production fighter artwork remain separate integration gates.
