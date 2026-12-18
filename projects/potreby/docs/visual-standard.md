# Potreby visual standard

The full user-owned `POTREBY_CANON_v1.md` remains normative. This document is a concise implementation checklist, not a replacement for the full 100-rule source.

1. Lock fighter proportions, anchors and pixel-grid rules; keep character silhouettes distinguishable at gameplay scale.
2. Use controlled indexed palettes, readable luminance steps and accessible contrast.
3. Keep key light, cast shadows, rim light and stage lighting coherent.
4. Define deterministic animation clips with explicit startup/active/recovery frame data.
5. Keep hit, block, counter, guard-break and special-move VFX in a consistent visual hierarchy.
6. Preserve clear HUD hierarchy for health, stamina, meter, timer, combo and round state.
7. Store fighter moves, frame data, hurtboxes, hitboxes and palette data separately from renderer code.
8. Provide collision, frame-data, hurtbox and hitbox debug overlays.
9. Automate sprite slicing, atlas packing, naming validation and palette checks.
10. Add deterministic screenshot/visual regression checks for fighters, arenas, HUD and VFX.

Acceptance gates: no unapproved roster entries; no placeholder workbook names in released content; no final-art claim while silhouettes are procedural; stable reference screenshots at fixed resolution and frame.
