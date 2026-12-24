# Potreby native full-body fighter artwork

The 15 playable fighters each have an individual 64-frame SVG atlas in the sibling project asset directory `projects/potreby/assets/fighters/`. The native C++20 host uses a build-time rasterizer to extract each fighter's authored `idle_0` frame, preserve its transparency, and assemble one 5×3 PNG sheet.

## Active roster mapping

The 15 atlas cells map in exact selectable order: Ivan, Mora, Kurt, Vita, R-01, Blop, Shadow, Skech, Vera, Leia, Marta, Nika, Boris, Max and Shcherbaty. Each slot is sourced from its own SVG atlas and uniqueness is validated before the PNG is emitted.

The machine-readable mapping is `fighter-fullbody-index.v1.json`. Archived source profiles remain non-selectable and do not change the 15-fighter roster.

## Rendering and build

CMake runs `tools/potreby/rasterize_fighter_atlas.py` to generate `build/potreby/assets/fighters/fighter-sprite-atlas-1.png`. It is also used by Potreby package staging. The native renderer reads this transparent atlas directly and mirrors within each 256px cell for player two. Collision and combat state remain controlled by the simulation, not the art.

If a source SVG is absent or duplicate art is detected, the build fails instead of displaying geometric fallback figures.

Verification:

```sh
python -m pip install cairosvg pillow
python projects/potreby/unpacked-source-v0.5.0/tools/potreby/rasterize_fighter_atlas.py \
  --svg-dir projects/potreby/assets/fighters \
  --roster projects/potreby/unpacked-source-v0.5.0/data/fighters.v1.json \
  --output build/potreby/assets/fighters/fighter-sprite-atlas-1.png
build/potreby/bin/potreby --asset-audit
ctest --test-dir build/potreby --output-on-failure
```
