# Potreby fighter artwork

The `fighters_atlas.png` file is the original 256×256 indexed 4×4 atlas with fourteen approved 64×64 portraits. Fighter IDs 1–14 map row-major through `fighter-art-index.json`.

Shcherbaty (fighter ID 15) is the only playable character without a Library portrait in this package. The native host draws his amber-tooth portrait and full-body silhouette procedurally so no unapproved artwork is fabricated or mapped onto another character.

The canonical 15-fighter visual identity contract is `../data/fighter-visual-identity.v1.json`. It preserves each fighter's silhouette, head/hair, costume, signature markers and palette, and lists substitutions to avoid. It is a direction/validation contract only; it does not convert concept portraits into production animation frames.
