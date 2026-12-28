# DAK Reaper platform operations

`platform_federation.rpr` checks subsystem ownership, duplicate IDs and explicit target maturity, then prepares integration plans. A target marked partial or planned is never silently promoted to verified or bootable.

The 55-system OS inventory is maintained by `DAK/system/core55_registry.rpr`. It reuses the existing DAK modules, records native source/evidence paths and keeps all operations plan-only. Focused regression coverage is in `tests/reaper/system_core_55_tests.rpr`.

DAK owns OS/kernel policy. Audio DSP and device processing remain exclusively in VentuSample; this folder contains no audio implementation.

Run from the repository root:

```sh
python -m reaper --check reaper-ops/platform_federation.rpr
python -m reaper reaper-ops/test_platform_federation.rpr
python -m reaper --check DAK/system/core55_registry.rpr
python -m reaper tests/reaper/system_core_55_tests.rpr
```
