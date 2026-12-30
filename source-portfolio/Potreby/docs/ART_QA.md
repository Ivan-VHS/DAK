# Sprite art QA gate

Every imported frame must be reviewed at native size before it is added to the shipping atlas. Automated checks can catch empty images, oversized frames, missing clips, and atlas-coordinate errors; they cannot reliably identify anatomical errors such as duplicated hands or malformed joints.

## Character consistency

- One approved design per fighter; clothing, hair, accessories, skin/hair palette, and silhouette remain stable across the full move set.
- Consistent head-to-body ratio, limb thickness, footwear scale, and perspective across frames.
- One ground baseline for grounded poses. Jump and fall poses may leave it, but their pivot stays at the fighter's ground anchor.
- No duplicated or detached hands/feet, extra limbs, merged fingers, broken joints, or impossible torso bends.
- Attack arcs must read clearly at gameplay scale and not obscure the fighter's hurtbox.

## Clip completeness

Every character must have all IDs in `content/roster.json`, including at least three combo clips plus the ultimate, hit reactions, fall/knockdown/get-up/lose, greetings, taunts, and random idle poses.

## Atlas packing

- PNG RGBA with transparent background.
- Frame images must fit the configured cell without non-uniform resizing.
- The packer bottom-aligns frames to keep a stable ground baseline.
- Filenames should be zero-padded (`0001.png`, `0002.png`, …) so chronological order is deterministic.
- Use `python tools/pack_atlas.py --require-all` for a release pack. The command must succeed before the asset pack is considered complete.
