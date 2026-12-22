# Potreby fighter artwork and animation assets

## Portrait references

The legacy `fighters_atlas.png` remains a 256×256 indexed 4×4 atlas with fourteen 64×64 portraits. Fighter IDs 1–14 map row-major through `fighter-art-index.json`. Shcherbaty (ID 15) has a separate procedural portrait reference. Portraits are not used as in-match animation frames.

## Full-body animation atlases

The `fighters/` directory contains fifteen distinct transparent SVG sprite atlases, one per playable fighter.

- Every page is 256×256 and contains sixteen 64×64 frames (4 columns × 4 rows).
- Row 0: four idle / stance frames.
- Row 1: four punch frames (anticipation, extension, contact, recovery).
- Row 2: four kick frames (chamber, lift, extension, recovery).
- Row 3: four guard frames (raise, hold, absorb, reset).
- Pivot is feet-centre (32,57); pixel sampling is nearest / crisp edges.
- Palette, punch style, kick style, guard style and per-frame tick durations are in `assets.v1.json`.
- Hitboxes and hurtboxes remain in gameplay definitions; the art never controls collision.

Use `tests/test_potreby_sprite_assets.py` to validate all fifteen atlas files, frame IDs, palettes and clip timing.
The interactive preview is `apps/potreby/preview/fighter-lab.html`. Serve the repository root locally with `python3 -m http.server 8000` and open `/apps/potreby/preview/fighter-lab.html`.

## Runtime boundary

The atlas source files are now present and registered as ready art assets. The packaged native renderer still needs to load these SVG pages, map authoritative 60 Hz combat state to the clip/frame metadata and pass screenshot visual-regression tests. The atlas files are not claimed as connected to the native game loop until that work is verified.
