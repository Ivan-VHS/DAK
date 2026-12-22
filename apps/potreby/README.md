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

## Helios / Industar optical arena add-on

The optional authoring pack adds **15 new stage concepts** and **9 lens profiles** inspired by the characteristic rendering vocabulary of Soviet Helios and Industar optics. It is adapted to the existing two-fighter Potreby identity rather than importing the source pack's placeholder fighter names:

- **AXIS-7** uses the source's angular, compressed and high-impact attack language, expressed through mineral-plate shear, sharp center highlights and restrained amber edge bloom.
- **LOOM-3** uses the source's curved, refractive and ribbon-like language, expressed through loop snaps, prism refraction and controlled peripheral swirl.
- Helios-style swirl/bokeh is restricted to distant background and selected atmosphere layers. Fighters, collision/debug geometry, projectiles, stage floor contact and HUD remain crisp nearest-neighbor pixels.
- The add-on is for **offline local 1×1 play**. It adds no matchmaking, server, online dependency, or system-wide audio module. The existing nine arena definitions and authoritative fighter/combat data are unchanged.

The complete source bundle is published at `releases/Potreby_Helios_Industar_Adaptation_v1.zip`. Extract it at the repository root to place `data/optical-arenas.v1.json`, the RPR authoring resource, the Russian integration note, strict JSON schema, and regression test into their canonical locations. The pack has dedicated regression tests in `tests/test_potreby_optical_pack.py`; `SHA256SUMS.json` inside the bundle records hashes for its contents.

**Integration boundary:** these are stage concepts, lens/material prompts and authoring metadata—not 15 shipped raster backgrounds or a running lens shader. `renderer_status` remains `not-integrated`; optical emulation remains disabled until the renderer, nearest-neighbor pipeline and golden-frame visual tests are qualified.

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

DAK currently has a bounded deterministic 2D simulation core, not a finished fighting-game renderer or sprite/animation asset pipeline. This integration validates style declarations and numeric metadata; it does not yet create raster sprite atlases, final arena backgrounds, animation frames, a HUD renderer, or a running lens shader. The optical add-on is authoring-ready and regression-checked, but runtime rendering remains a separate integration gate.
