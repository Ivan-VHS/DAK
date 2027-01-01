# Potreby — seven-fighter roster expansion

## Active visual roster
The canonical visual lineup now contains two established identities and five new abstract fighter concepts: AXIS-7, LOOM-3, EMBER-4, VEIL-2, BASTION-8, LANCE-5 and ECHO-9.

The five concepts derive only abstract visual cues from recent Library assets: red/black motion ribbons, violet crescent flow, heavy armor mass, a teal spear-vector, and a curled violet energy trail. All are re-designed as fully nonhuman geometric entities. No human face, anatomy, clothing, animation frame or character likeness is imported into Potreby runtime art.

## Source consolidation
The most recent 200 Library image entries were reviewed. The Kaito sprite sheet repeats the red/black street-fighter motif, so it is a style reference for EMBER-4, not a separate sixth fighter.
GitHub inspection found a separate 8-archetype experimental combat branch (Arven, Neris, Mael, Droma, Siven, Orna, Rauk, Tessa) and a recovered 16-name Ponble 0.2.0 legacy roster (Kaito, Akira, Valkor, Seira, Ren, Mira, Drago, Zero-9, Chronos, Kaguya, Iron Hans, Nyx, Aurelia, Vector-7, Ignis, Oracle). These source groups remain archived in data/roster.v1.json and are not silently merged into the seven active visual slots.

## Implementation boundary
AXIS-7 and LOOM-3 retain their existing combat contract state. The five new entries are visual concepts only; move definitions, hitboxes, palettes, sprite atlases and deterministic combat regression tests remain to be implemented. The roster image is a visual overview, not evidence that all seven already launch as playable fighters.
