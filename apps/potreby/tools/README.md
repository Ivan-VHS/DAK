# Potreby sprite tooling

- `build_sprite_assets.py`: source validation, frame segmentation, alpha
  normalization, deterministic multi-page atlas packing, metadata export and
  strict release gate.
- `requirements-sprites.txt`: pinned major-compatible Pillow dependency.

The current manifest deliberately has no source art. The first run should produce
a blocked report with zero exports, not fabricated art.
