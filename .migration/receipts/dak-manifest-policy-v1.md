# DAK system manifest migration receipt v1

**Status:** PARTIAL — structural system-manifest policy and evidence checking are represented in Reaper.
**Target:** `DAK/manifest_policy.rpr`
**Compatibility source retained:** `DAK/manifest.py`

## Ported

- Exact top-level and per-component field sets.
- Schema, name/version/kernel ABI bounds and supported architectures.
- Component count (1..64), required bootloader/kernel/initramfs/rootfs names and unique lowercase component IDs.
- Canonical relative path checks, component size bound (8 GiB), SHA-256 syntax and aggregate size limit (32 GiB).
- Optional evidence-map comparison for existence, regular-file status, root containment, symlink-free path, size and digest.
- Explicit no-execution/no-disk-write output.

## Host responsibilities retained

Python currently resolves the root directory, rejects symlinks and path escapes at every component, opens files with no-follow flags, checks descriptor identity and regular-file metadata, streams each component into SHA-256, and verifies byte lengths/digests. Reaper receives only the result of that trusted host inspection. The new module must not be used as a substitute for secure descriptor-based filesystem validation.

## Known gaps and retirement gate

- Reaper has no standard SHA-256 implementation; digests are only validated/compared, not calculated.
- Exact POSIX/Windows path canonicalization and control-character parity need differential testing.
- Integer-valued float distinction remains unavailable in `kind(number)`.
- The test fixture is authored but not confirmed in CI; no Python/Reaper differential run or production switch was made.

Keep `DAK/manifest.py` until the filesystem/hash provider is qualified, including symlink races and no-follow descriptor identity, all evidence vectors match, the Reaper fixture passes in CI, and the system-build caller consumes the Reaper decision.