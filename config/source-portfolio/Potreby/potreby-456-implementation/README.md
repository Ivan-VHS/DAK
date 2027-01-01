# Potreby — implementation slice from the 456-point audit

This package contains an implementation patch set for the active native source of `Ivan-VHS/Potreby`.

**Delivered in code:**
- monotonic 60 Hz host presentation pacing instead of the approximate 16 ms sleep;
- effect simulation moved out of `drawFight()` so draw calls no longer advance particles, hit flash or shake;
- elapsed-time-scaled effect updates that respect the existing slow-motion mode;
- two headless tests that compare host-frame partitions against a fixed-tick simulation and compare the combat event stream;
- a dedicated GitHub Actions gate for the native build, CTest, project-data validation and the existing repository audit.

**Not delivered by this slice:** the remaining items in the 456-point audit, actual Reaper/DAK integration acceptance, art/asset rights work, physical-device performance measurements, audio hardware checks or human balance playtests. Potreby's existing policy against adding audio-production modules is preserved.

## Files

- `0001-fix-60hz-host-loop-and-render-purity.patch` — host loop and render-purity implementation, plus a new test source.
- `0002-wire-host-clock-tests.patch` — adds the new test to the active CMake build.
- `0003-host-loop-ci-and-audit.patch` — adds a targeted CI workflow.
- `004-HOST-LOOP-60HZ.md` — implementation explanation and verification commands.
- `APPLY.sh` — applies the patches only when the working tree is at the inspected base commit.
- `SHA256SUMS.txt` — checksums for the deliverables.

## Apply safely

Extract the package, then from the root of the matching Potreby checkout run:

```sh
/path/to/potreby-456-implementation/APPLY.sh .
```

The script refuses automatic application when `HEAD` differs from the inspected base commit. For a newer `main`, review and rebase the patch instead of forcing it.
