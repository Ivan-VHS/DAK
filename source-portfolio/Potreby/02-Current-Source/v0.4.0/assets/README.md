# Potreby fighter artwork

The `fighters/` directory contains the first imported fighter portrait atlas and its source index.

- `fighters_atlas.png` — 256×256 indexed PNG atlas, 4 columns × 4 rows, 64×64 pixels per tile.
- `fighter-art-index.json` — stable fighter IDs, tile coordinates, source artwork names and provenance notes.
- The atlas has fourteen named entries in `fighter_id` order. Eight correspond to the original named lineup, six to the explicitly marked expansion lineup.
- The additional unnamed portraits visible in the wider roster screen remain unassigned and are not treated as playable characters.

The atlas is used by the native fighter select, gallery and match HUD. It is portrait art, not a frame-by-frame fighting sprite sheet; collision geometry and animation timing are not inferred from these images. The battle viewport still uses distinct stylized vector silhouettes pending approved full-body animation sheets.

## Fighter artwork v0.4.0

- `fighters/fighters_atlas.png`: 14 image-backed 64×64 portraits, row-major by fighter ID.
- `fighters/fighter-art-index.json`: portrait-to-fighter mapping, source compositions and provenance.
- Individual 64×64 crops are stored in the Library at `/Potreby/Character Art/Portrait Crops`.
- Vera’s five-pose reference strip is stored in `/Potreby/Character Art/Animation References`; it is not production animation data.

The eight Potreby source compositions are kept in the ChatGPT Library at `/Potreby/Character Art/Original Artwork`; the separate PONDL crossover is in `/Potreby/Character Art/Legacy References`.
