# Potreby Reaper operations

`motion_asset_audit.rpr` verifies the existing 29-slot fighter roster, 33 declared motion clips per fighter, separate right/left hand and leg attack identifiers, 60 Hz combat simulation and 12 Hz procedural pose sampling. It preserves the explicit distinction between runtime-generated skeletal tracks and authored raster sprite sheets.

The module does not add an audio engine or claim new operating-system targets. The verified build profile remains Linux x86_64, X11 and C++20 until other targets have build and runtime evidence.

Run from the repository root:

```sh
python -m reaper --check reaper-ops/motion_asset_audit.rpr
python -m reaper reaper-ops/test_motion_asset_audit.rpr
```
