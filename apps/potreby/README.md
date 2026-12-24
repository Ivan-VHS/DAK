# Potreby visual contract

This package keeps the 100-rule visual standard and its machine-readable render profile. The rules define pixel-grid discipline, palette/contrast, lighting, animation timing, VFX limits, HUD readability and the asset pipeline.

The two retired custom fighter concepts and their dedicated vector artwork have been removed from active game content. The active Potreby roster is the retained 13-fighter catalog in `projects/potreby/data/fighters.v1.json`; the combat match still contains two simultaneous fighter slots.

The visual contract remains useful as a general production standard. It does not designate character identities, approve replacement artwork or claim that production-ready animation atlases exist. The concept-reference strips elsewhere in the repository are preview-only and are not runtime sprite sheets.

## Verification

```sh
python -m pip install jsonschema
python -m unittest tests.test_potreby_visual_profile -v
```

The checks validate the general render profile, preserve all 100 source rules and assert that retired fighter IDs, assets and runtime integrations do not return to the active package.

## Delivery boundary

Potreby retains its deterministic combat core, 13-fighter data catalog, arenas and native host. Production-quality frame atlases, transparent per-frame exports, frame timing, hitbox-aligned animation and final golden-frame visual verification remain separate art-pipeline work. The visual standard is not evidence that those assets have already been delivered.
