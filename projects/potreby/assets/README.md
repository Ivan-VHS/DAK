# Potreby fighter artwork

The `fighters_atlas.png` file is the original 256×256 indexed 4×4 atlas with fourteen approved 64×64 portraits. Fighter IDs 1–14 map row-major through `fighter-art-index.json`.

Shcherbaty (fighter ID 15) is the only playable character without a Library portrait in this package. The native host draws his amber-tooth portrait and full-body silhouette procedurally so no unapproved artwork is fabricated or mapped onto another character.

## Fighter roster concept atlas

- `artwork/potreby-fighter-roster-concept-atlas-2026-12-23.png` — original 2172×724 RGBA PNG, stored unchanged.
- SHA-256: `c780acfdb5fda029b1b0c2f1d1586e90a3beacbbd1d73558fc225ce2a9803f09`.
- This is a visual concept/reference sheet with a 15-slot concept roster and a sample animation strip. It is not a production-ready runtime sprite atlas and does not alter the canonical playable roster.
- Before runtime use, author individual fighter atlases and explicit frame rectangles, pivots, palettes, animation clips, and hitbox/hurtbox metadata, then validate them through the host asset importer and visual regression tests.
