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
