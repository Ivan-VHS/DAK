# Potreby asset-manifest validation migration receipt v1

**Status:** PARTIAL — structural manifest checks are represented in Reaper.
**Target:** `reaper/tools/validate_asset_manifests.rpr`
**Compatibility source retained:** `tools/validate_assets.py`

## Ported

- Moveset schema/version, required fields, unique IDs, positive frame counts, non-negative damage/hitstop, numeric range/pushback, hitbox shape and active-window bounds.
- Sprite-atlas schema, grid/cell/dimension consistency, slot count, positive unique fighter IDs, atlas-cell geometry, sprite bounds, PNG evidence, expected SHA-256 and payload dimensions.
- Audio schema, WAV count, safe relative paths, SHA-256 syntax and evidence comparison, positive channel/rate metadata, and WAV channels/rate/bit depth/duration tolerance.
- Presentation layer schema/version, optical pass disabled-by-default policy and the exact Helios/Industar layer pair.

## Host responsibilities retained

The host adapter parses source JSON, enumerates asset files without following unsafe symlinks, reads bytes, calculates SHA-256, inspects PNG headers/dimensions and obtains WAV metadata. Reaper receives a read-only evidence map and checks the manifest against it. The module does not open files or access the filesystem.

## Known gaps

- Python's `isinstance(x, int)` and bool-vs-int distinction cannot be expressed exactly with the current Reaper `number` kind. Whole-valued Reaper numbers are accepted; integer-valued floats are not distinguished.
- Python's `math.isclose` default relative tolerance is omitted; the Reaper port applies the explicit absolute 0.02-second duration tolerance from the script.
- MP3 bit-rate/content parsing and non-WAV codec-level validation remain in the host evidence provider.
- The source-level fixture is authored but has not been executed; no differential run against the Python validator has been completed.
- The Python CLI, argparse, JSON loading, payload hashing and media inspection remain in place.

Do not retire `tools/validate_assets.py` until the filesystem/media evidence provider is qualified on target platforms, source JSON and binary payload test vectors match, all Reaper fixtures run in CI, and the actual CLI invokes the Reaper policy.
