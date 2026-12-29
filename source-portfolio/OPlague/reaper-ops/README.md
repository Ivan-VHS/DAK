# OPlague Reaper operations

`driver_evidence.rpr` audits supplied driver-package metadata, signatures, catalog matching, hardware IDs, OS build declarations and inventory drift. It produces a review record only.

It does not install, remove, enable, disable or modify drivers. Real device changes remain within the OPlague Windows host adapter, with elevation, explicit per-device confirmation and post-change verification.

Run from the repository root:

```sh
python -m reaper --check reaper-ops/driver_evidence.rpr
python -m reaper reaper-ops/test_driver_evidence.rpr
```
