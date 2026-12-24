# Potreby Sprite Pipeline v1

This pipeline targets the current app-level Potreby roster only: Ivan (ID 1) and
Mora (ID 2). It does not import the retired character concepts or old roster IDs.

## Current state

The active roster marks both fighters `production-art-pending`; the app-level art
registry is empty. The source contract in `sprite-source.v1.json` therefore has
`source: null` and no authored clips. Running the pipeline in this state writes a
blocked report and does not create placeholder sprites.

## Import and export contract

An approved source atlas must be registered with its SHA-256, dimensions and alpha
mode. Each fighter then declares eight authored clips: `idle`, `walk`, `punch`,
`kick`, `block`, `hit`, `fall` and `special`.

Every frame requires an integer source rectangle, stable asset ID, 60 Hz
`duration_ticks`, an explicit `root-center` pivot, hurtbox data and hitbox data.
Active attack frames require a hitbox. The tool does not infer frames, timing,
pivots or gameplay boxes from a static concept sheet.

Exports use RGBA8, premultiplied alpha, nearest sampling, three-pixel transparent
padding with edge extrusion, 2048×2048 atlas pages and the integer 3× scale from
the visual profile. Frame order and packing are deterministic.

## Run

```sh
python -m pip install -r apps/potreby/tools/requirements-sprites.txt
python apps/potreby/tools/build_sprite_assets.py \
  --manifest apps/potreby/visual/sprite-source.v1.json \
  --output build/potreby-sprite-pipeline
```

Add `--strict-release` to return a non-zero exit code while any release gate is
open. A successful export still requires golden-frame visual regression and
rights/art-direction review before release promotion.

## Renderer boundary

The packet builder API is `dak_game_render_build_frame` in the shared DAK game
engine. It prepares sorted GPU instances and batch ranges; it is not itself a
GPU backend. The current app-level Potreby does not yet own a production X11
presentation host. Do not backport the retired `projects/potreby` host or bind its
old art to this app. A platform presenter must consume the validated runtime
catalog and the packet builder output as a separate integration gate.
