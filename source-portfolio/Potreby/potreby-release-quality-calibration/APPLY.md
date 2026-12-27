# Potreby release-quality integration overlay

This package contains a repository-relative overlay for `Ivan-VHS/Potreby`.
It adds a pinned ecosystem calibration, release preflight, integrated CI gates,
a tagged-release qualification workflow and Reaper acceptance checks.

## Apply directly to an existing checkout

Extract the archive, then run the included safe apply utility against a fresh
Potreby checkout:

```sh
python apply_overlay.py /path/to/Potreby --dry-run
python apply_overlay.py /path/to/Potreby
```

The utility verifies every overlay file against `SHA256SUMS`, confirms that the
canonical Potreby CMake/project/DAK files and the existing install-transaction
helper are present, backs up every replaced file under
`.potreby-calibration-backup/<UTC timestamp>/`, then atomically replaces the
11 repository files. It does not modify `main`, commit, push, or rewrite source
history.

After applying, review the backup and run the CI commands in
`docs/ECOSYSTEM_CALIBRATION_AND_RELEASE.md` from the repository root.

## What is integrated

- `Manifests/ecosystem-calibration.v1.json` pins all eight peer repositories:
  Reaper, Pytyliki, OPlague, VentuSample, DAK, Kaskad, SAM and Kungen.
- `tools/validate_ecosystem.py` checks peer SHA, Git object format, required
  module surfaces, Potreby/DAK boundaries and produces a complete source-module
  path inventory, declared capability domains, module surfaces, integration
  rules and per-repository SHA-256 digests.
- `tools/release_preflight.py` verifies the project/CMake versions, CLI
  self-tests, staged installation, archive paths, binary identity, package
  contents, ecosystem report and release checksums.
- CI, release, peer-calibration and Reaper contract workflows run these checks.
- Release artifacts include the standalone binary, installable archive,
  `ECOSYSTEM-CALIBRATION.json`, `RELEASE-MANIFEST.json` and `SHA256SUMS`.
- Release and calibration docs describe the actual build commands and product
  capability boundaries.

Peer runtimes are not vendored into Potreby. Audio production/DSP remains in
VentuSample. Reaper stays the canonical deterministic 60 Hz runtime; DAK
process launch and privileged access remain disabled until implemented and
verified. No online PvP, rollback, final animation or runtime-audio capability
is claimed by this overlay.

## Verification performed for this overlay

- 12 unit tests pass, including synthetic SHA-1 and SHA-256 Git checkouts,
  path-traversal rejection, binary identity checks, archive checks and release
  inventory/checksum output.
- Four GitHub Actions YAML files parse successfully.
- All 26 embedded shell `run` blocks pass `bash -n`.
- Python modules compile successfully.

The full native CMake/X11 build and actual peer checkout verification require
an applied checkout and GitHub Actions runner. A GitHub API rate limit blocked
remote commit/PR creation during this session; the remote branch created for
this work contains no verified commit yet.
