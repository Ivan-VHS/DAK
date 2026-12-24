# Potreby fighter art sources

## Canonical SVG atlas set

The repository and game package contain one transparent SVG atlas for every selectable fighter under assets/fighters/. Each atlas has a 512×512 viewBox arranged as an 8×8 grid. Every cell is 64×64 pixels with a feet pivot at (32,57). All 15 files share the same ordered 64-frame contract at 60 Hz.

| Clip group | Frames | Playback |
|---|---:|---|
| idle | 8 | loop |
| walk | 8 | loop |
| punch | 12 | once |
| kick | 12 | once |
| guard | 8 | loop |
| hit | 8 | once |
| special | 8 | once |
| **Total** | **64** | |

The roster contains 960 authored vector frame groups in total. Source paths and frame dimensions are stored in assets/assets.v1.json.

## Rendering boundary

The SVG atlases are committed source art and included in the .pak. They are not yet consumed by the live Qt fighter renderer. The manifest deliberately distinguishes source status source_atlas_committed from renderer status not_consumed_by_qt_host.

A renderer importer still needs to rasterize SVG groups with transparency, preserve pivot and clip order, register each atlas with the HopeYouRise sprite/animation API, and feed the resulting draw records into the Qt render loop. This must not alter combat timing, hitboxes, damage or replay hashes.

The 15 SVGs use 7–10 unique authored hex colors each. Palette profile data remains a separate visual-design contract, not a packed hardware LUT.

## Validation

tests/test_fighter_presentation.py parses every SVG with Python's standard library. It verifies the 512×512 viewBox, 8×8 grid metadata, 64 exact frame-group IDs and order, canonical fighter ordering and manifest paths. CI runs this validation through CTest.
