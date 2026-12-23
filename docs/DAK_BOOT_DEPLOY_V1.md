# DAK Boot & Deploy v1

## Purpose

DAK Boot & Deploy is the profile-aware distribution and deployment gate for **DAK** and **DAK Anthem**. It is not a universal firmware flasher. The first release provides target discovery, a non-destructive plan, signed-release retrieval and local image hash verification.

## Current implementation

- Python reference CLI: `python -m dak.deploy.cli`
- C11 authorization gate: `include/dak/deploy_gate.h` and `native/deploy/deploy_gate.c`
- Reaper policy contract: `targets/dak/deploy_contract_v1.rpr` in the Reaper repository
- Target registry: `dak/deploy/profiles.v1.json`
- Publisher trust store: `dak/deploy/trusted-keys.v1.json`

The C11 gate is a pure policy function. It does not access disks, firmware, USB controllers, Android fastboot or Apple devices.

## Quick start

```sh
PYTHONPATH=. python -m dak.deploy.cli host
PYTHONPATH=. python -m dak.deploy.cli profiles
PYTHONPATH=. python -m dak.deploy.cli plan --product dak --target pc-uefi-x86_64 --json
PYTHONPATH=. python -m dak.deploy.cli plan --product dak-anthem --target android-aarch64 --json
PYTHONPATH=. python -m dak.deploy.cli selftest
```

To verify a local image against a digest obtained from a trusted release manifest:

```sh
PYTHONPATH=. python -m dak.deploy.cli verify ./DAK.iso --sha256 <64-hex-digest>
```

`fetch` retrieves assets only from the fixed `Ivan-VHS/DAK` GitHub Releases endpoint. A release must publish `DAK-DEPLOY-MANIFEST.v1.json`, `DAK-DEPLOY-MANIFEST.v1.sig`, and the exact artifact declared by the manifest. The manifest is verified with an Ed25519 key in the local trusted-key ring, and the artifact is checked against its signed SHA-256 and byte size. No release key is currently provisioned in the repository trust store; release downloads intentionally fail closed until the publisher key is added through a reviewed change.

## Product and target IDs

### DAK Anthem readiness

`dak-anthem` is registered as a product ID so both product lines can share the same release and verification contract. The current repository snapshot does not yet provide a separately qualified DAK Anthem image or signed release asset. Product registration is not evidence that a downloadable build exists.

Products: `dak`, `dak-anthem`.

Target IDs are explicit and stable. The current catalog marks x86_64 UEFI as experimental, generic ARM64 and Android ARM64 as adapter-pending, and iOS as blocked. A target becomes `verified` only after a reproducible image, signed manifest, hardware-specific boot adapter, recovery path and independent test evidence are published.

Android support is per exact device model and board revision; `aarch64` by itself is insufficient. A phone profile must record bootloader state, partition layout, vendor interfaces, verified-boot constraints, required firmware and a tested recovery route.

The iOS profile is inspection-only. This project does not bypass Apple secure boot, exploit bootloaders or promise replacing iOS / installing a second OS on arbitrary iPhones or iPads.

## Release manifest contract

Each product/target release publishes a JSON manifest with this shape:

```json
{
  "schema": "dak.deploy.manifest.v1",
  "publisher": "Ivan-VHS",
  "key_id": "dak-release-ed25519-1",
  "product_id": "dak",
  "version": "v1.0.0",
  "source_commit": "<40-character commit SHA>",
  "target": {
    "id": "pc-uefi-x86_64",
    "architecture": "x86_64",
    "boot_protocol": "limine-uefi"
  },
  "artifact": {
    "name": "DAK-x86_64.iso",
    "format": "iso",
    "sha256": "<64-character lowercase SHA-256>",
    "size_bytes": 123456789
  }
}
```

The signature is a detached base64 Ed25519 signature over the exact UTF-8 manifest bytes. The trusted-key file stores raw 32-byte Ed25519 public keys as base64 and is intentionally empty until the publisher provisions a key. GitHub's asset digest, when present, is checked as an additional consistency signal.

## Safety boundary

Version 1 never writes a USB stick or raw block device, installs an OS, changes partitions, flashes firmware, unlocks bootloaders, extracts downloaded archives or executes downloaded files. Its `fetch` command writes a verified download bundle and a receipt only. The C11 gate denies write/install operations unless a profile is verified and the relevant hardware adapter, exact-device identity, recovery path and explicit confirmation are all present. Firmware flashing is always denied in v1.

This means the current implementation can safely prepare and verify release payloads, but it does not claim that DAK or DAK Anthem is currently installable on every listed target. The target registry is a capability ledger, not a marketing compatibility list.
