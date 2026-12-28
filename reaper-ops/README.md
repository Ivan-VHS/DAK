# Duck Reaper platform operations

`platform_federation.rpr` checks subsystem ownership, duplicate IDs and explicit target maturity, then prepares integration plans. A target marked partial or planned is never silently promoted to verified or bootable.

This module does not implement a kernel, driver, compositor, audio engine or privileged system service. Duck owns OS/kernel policy. Audio DSP and device processing remain exclusively in VentuSample; this folder contains no audio implementation.

Run from the repository root:

```sh
python -m reaper --check reaper-ops/platform_federation.rpr
python -m reaper reaper-ops/test_platform_federation.rpr
```
