# Potreby

Potreby is the DAK fighting-game package. This increment adds the 100-rule visual standard and a validation layer built around Reaper policy and a native DAK C17 contract.

## Included

The visual contract remains useful as a general production standard. It does not designate character identities, approve replacement artwork or claim that production-ready animation atlases exist. The concept-reference strips elsewhere in the repository are preview-only and are not runtime sprite sheets.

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

Potreby retains its deterministic combat core, 13-fighter data catalog, arenas and native host. Production-quality frame atlases, transparent per-frame exports, frame timing, hitbox-aligned animation and final golden-frame visual verification remain separate art-pipeline work. The visual standard is not evidence that those assets have already been delivered.
