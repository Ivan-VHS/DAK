# Potreby

Potreby is the DAK fighting-game package. This increment adds the 100-rule visual standard and a validation layer built around Reaper policy and a native DAK C17 contract.

## Included

- The complete 100-rule source standard in `visual/standard.v1.ru.md`.
- A machine-readable baseline in `visual/profile.v1.json`: 480×270 logical canvas, integer 3× scale, 24-color fighter palette budget, 800‰ background saturation, 60 Hz logic, one key light, and a readable HUD profile.
- A roster containing only Ivan and Mora, redesigned as fully nonhuman entities. Public screenshots show callsigns only (`AXIS-7`, `LOOM-3`); internal roster names are not rendered.
- Ivan is **Obelisk Drift**: five asymmetric basalt/ceramic plates orbit an empty offset axis; no head, face, limbs or torso.
- Mora is **Tidal Lattice**: a continuous horizontal torus-knot ribbon with three orbiting prisms; no head, face, limbs or torso.
- Original vector source art in `art/`: faceted mineral plates for AXIS-7 and a continuous opaline ribbon with three distinct prisms for LOOM-3. Both standalone masters have transparent backgrounds and a protected clear edge.
- `art/lineup.v1.svg` is a static public-call-sign preview. Its embedded character geometry is tested against the standalone master SVGs to prevent visual drift.
- CI parses and rasterizes the SVG sources at the configured 3× integer scale; checks transparent margins, canvas bounds, palette budget, SVG safety and lineup/master parity. These checks qualify source-art integrity, not final gameplay rendering.
- Photographic portraits, skin/hair/clothing, source-photo projection and real-person likeness are prohibited.
- Reaper contracts for global style, fighter, roster, arena, HUD, animation and VFX profiles.
- A native C17 validator for the measured numeric render profile, with regression coverage.
- CI checks for Reaper's reference runtime and VM, JSON profile data and native C17 tests.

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

DAK currently has a bounded deterministic 2D simulation core, not a finished fighting-game renderer or sprite/animation asset pipeline. This integration validates style declarations and numeric metadata; it does not yet create production animation atlases, arenas, animation frame sequences, a HUD renderer, hitboxes, move data or a playable match. The original vector creature sources are checked by an actual 3× raster pass, but the renderer and gameplay atlas pipeline are still not integrated. Pixel-level gameplay comparisons, atlas import/build, golden frames, frame-by-frame visual diffs and real-match qualification remain separate release gates.
