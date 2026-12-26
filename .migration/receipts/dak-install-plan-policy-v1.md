# DAK installation preflight migration receipt v1

**Status:** PARTIAL — profile/host validation and the non-destructive decision plan are represented in Reaper.
**Target:** `DAK/install_plan_policy.rpr`
**Compatibility source retained:** `DAK/install_plan.py`

## Ported

- Exact profile and host map shape, schema identity and supported architectures/firmware modes.
- Positive whole-number memory/storage requirements, typed boolean profile flags and nullable host evidence.
- Architecture, memory, storage, firmware, Secure Boot, TPM and data-backup checks.
- Three-state result policy: `ready`, `incomplete`, or `blocked`.
- Nine-stage install sequence only when all required evidence is complete and successful.
- Canonical Duck boot-chain labels and explicit no-disk-write/no-firmware-change guarantees.

## Host responsibilities retained

The Python implementation computes a SHA-256 digest over canonical JSON, reads profile/host files, exposes the CLI and prints the final plan. The Reaper reference runtime has no standard SHA-256 builtin; the Reaper result therefore marks the digest as provider-required. JSON loading, host probing, canonical byte encoding and SHA-256 must remain trusted host effects.

## Known gaps

- Integer-valued float parity: Reaper's current `kind(number)` groups integer and float values; fractional values are rejected, but `1.0` cannot be distinguished from `1`.
- No production caller switch and no deletion of the Python module.
- The fixture is authored but has not yet been observed executing in CI.
- This policy is preflight only; it never partitions disks, writes boot sectors, enrolls firmware keys, or performs installation.

Do not retire the Python CLI until its input provider, canonical JSON encoder, SHA-256 provider and host evidence acquisition are qualified and cross-checked, the Reaper fixture passes in CI, and the production preflight command consumes the Reaper decision.
