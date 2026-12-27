# Potreby combat sprite atlas

- Source layout: 5 columns × 3 rows.
- Runtime layout: 640 × 384 pixels, 128 × 128 per cell.
- Slots 1–14 bind to the current named roster in FIGHTERS array order.
- Slot 15 is intentionally a reserve; it has no assigned game identity.
- Original full-resolution artwork remains separately preserved outside this compact runtime atlas.
- Each source image is a single pose, not a complete animation strip.
- The CMake build reconstructs combat_pose_atlas.png from combat_pose_atlas.b64/part-*.txt and verifies the expected SHA-256 digest.

No repeated frames are fabricated to fill animation clips. Missing animation states use the existing procedural/vector renderer until authored frame sequences are added.
