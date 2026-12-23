# DAK ANTHEM Mobile Bring-Up

This folder is the compatibility and image-verification layer for DAK ANTHEM. It is deliberately **not** a universal phone flasher.

## Current support status

The production compatibility registry in device_profiles.json is intentionally empty. No physical handset is marked supported until its exact model, codename, board revision, SoC revision, boot chain, partition map, drivers and recovery path have been verified on hardware.

A device must match one complete profile. Vendor or model wildcards, family-level claims such as "all Android phones", and an iPhone-wide profile are rejected. Unsupported or ambiguous devices fail closed.

The current implementation performs:
- strict JSON parsing, including duplicate-key and non-finite-number rejection;
- exact target-profile matching;
- image path confinement (no absolute paths, traversal or symlinks);
- per-image SHA-256 and byte-size verification;
- partition allowlist and capacity checks;
- bootloader, battery, recovery and anti-rollback preflight from caller-supplied facts;
- deterministic dry-run ordering and a host-side audit record.

It intentionally performs **no USB probing, bootloader unlocking, partition writes, flashing, modem changes, or protected-storage access**. Device facts supplied to the CLI are treated as evidence provided by the caller, not as hardware-attested measurements.

## Commands

Verify a bundle after a reviewed device profile has been added:

~~~sh
python3 mobile/bringup/bringup.py validate \
  --manifest ./bundle/manifest.json \
  --profiles mobile/bringup/device_profiles.json
~~~

Create a non-writing dry-run plan from facts collected and reviewed separately:

~~~sh
python3 mobile/bringup/bringup.py dry-run \
  --manifest ./bundle/manifest.json \
  --profiles mobile/bringup/device_profiles.json \
  --device-facts ./device-facts.json \
  --audit-log ./out/mobile-bringup-audit.jsonl
~~~

The --allow-test-profile flag is reserved for fixture-only tests. It does not add a device to the production support list and does not enable installation.

## Manifest format

A manifest is strict and versioned. Image paths are relative to the manifest directory.

~~~json
{
  "schema_version": "1.0",
  "product": "DAK ANTHEM",
  "build_id": "nightly-0001",
  "target_profile_id": "exact-device-board-rev1",
  "rollback_index": 1,
  "images": [
    {
      "partition": "boot",
      "file": "images/boot.img",
      "size_bytes": 4096,
      "sha256": "<64 lowercase hex characters>",
      "order": 10
    }
  ]
}
~~~

The example is illustrative; it is not a real build manifest or a supported target. A profile must declare the exact approved partitions and their capacities. Persistent identity, modem calibration, user data, key storage, FRP and other protected partitions are forbidden by this pipeline.

## Device profile admission

A profile may be assigned status "supported" only after maintainers record evidence for the exact hardware revision:
1. Confirm vendor, commercial model, codename, board revision and SoC revision.
2. Verify the boot chain and documented unlock/authorization path for that exact revision.
3. Verify partition names, capacities and image formats from authoritative device-specific sources.
4. Confirm kernel, display, storage, USB, power and recovery support; document any unavailable drivers.
5. Test recovery entry and recovery exit on a sacrificial device, with backups and a reviewed rollback procedure.
6. Review anti-rollback behavior, verified-boot requirements and image signing policy.
7. Run the complete CI suite and independent hardware tests. Record source, date, operator and evidence without publishing device serials or secrets.

A test fixture must remain status "test-only". It is never evidence of physical-device compatibility.

## Languages and integration

- **Python** implements the tested verifier and CLI using only the standard library (Python 3.10+).
- **Reaper (.rpr)** records the orchestration contract and non-writing safety policy.
- **GitHub Actions YAML** runs compile and unit-test checks on repository-hosted runners.

The existing mobile/backend remains the local-only mobile runtime; this bring-up layer is separate from native app/UI integration. See mobile/COMMAND_DECK.md for the current mobile visual/runtime maturity boundary.

## CI and outputs

GitHub Actions checks syntax and unit tests. This workflow does not publish a flashable artifact because the production device registry currently has no verified hardware profiles. Once a profile and a reproducible device-specific build exist, artifact publication can be added per profile, with provenance, signed manifests and hardware test evidence.

**No "install on any phone" claim is made.** Android and iOS have distinct boot/security models, and many devices require proprietary boot components and device-specific drivers. iPhones must not be treated as generic Android/UEFI targets.
