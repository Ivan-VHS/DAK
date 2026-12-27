# Driver rollback evidence v1

**Status:** implemented read-only package-archive verification; no driver installation, removal or rollback operation is included.

OPlague's snapshot command records a full SHA-256 for each inspected UDRV ZIP archive. The rollback evidence command compares those exact archive bytes with files supplied by the operator. It answers one narrow question: are the exact package archives named by that snapshot still present?

It does not prove the package is authentic, compatible with the current OS/device, correctly signed, or sufficient to restore a machine. It does not create a Windows restore point or perform a rollback.

## Evidence semantics

The report uses the versioned schema `oplage.rollback-evidence.v1`.

- `verified`: an archive file's SHA-256 matches the package digest recorded in the baseline snapshot.
- `not_archived`: the snapshot contains a valid package digest but no selected file matches it.
- `baseline_hash_missing`: the snapshot has no valid package digest for that package. The result remains unknown, not a pass.
- `rollback_ready`: true only when the snapshot contains at least one package and every package has a matching archive file.
- `rollback_executed`, `install_attempted` and `system_modified` are always false.

Input package files are opened read-only, required to be regular files and bounded to 2 GiB each. Snapshot export records a complete archive hash for regular UDRV ZIP files. Directory-form UDRV packages can still be inspected, but they do not have a single archive byte stream; their package hash is null and rollback readiness remains unknown until a ZIP archive is captured in a new snapshot. The tool hashes streams in 1 MiB chunks and checks file identity/size/timestamps before and after hashing to detect ordinary concurrent modifications. Symlinks are rejected. Snapshot JSON is read through the existing bounded, strict snapshot reader and its canonical digest and derived metrics are validated before use.

SHA-256 proves byte equality with the supplied baseline digest; it is not a publisher signature or a cryptographic attestation of the source snapshot. Protect baseline snapshots and archives accordingly.

## CLI

```sh
python -m tools.rollback_evidence \
  --snapshot path/to/before-change.snapshot.json \
  --package archive/previous-driver.udrv \
  --package archive/second-driver.udrv
```

Output is stable, indented JSON on stdout.

Exit codes:
- `0`: every baseline package hash is present among the selected archive files.
- `3`: at least one package is missing, changed or lacks a baseline hash.
- `2`: invalid input, unreadable file, invalid snapshot or unsupported file.

The command never installs, stages, extracts, loads, removes or restores driver packages.

## Python API

```python
from tools.federation import _read_json
from tools.rollback_evidence import build_rollback_evidence

snapshot = _read_json("before-change.snapshot.json")
report = build_rollback_evidence(snapshot, ["archive/previous-driver.udrv"])
print(report["rollback_ready"])
```

## Verification

The unit tests cover exact content matches, missing/changed bytes, missing baseline hashes, snapshot tampering, symlink rejection, empty/oversized input, duplicate paths and repeated package content. The latter is valid: two baseline package records may refer to identical bytes.

Run the offline suite with:

```sh
python -m unittest discover -s tests -v
```

## Next boundary

This is evidence for later human review, not an automatic rollback plan. A real maintenance adapter would separately need authorization, a restore-point or recoverable package check, an explicit confirmation step, an append-only transaction log, post-change health checks and a tested recovery path.
