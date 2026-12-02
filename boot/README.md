# Boot foundation

This directory contains the boot and image-building entry points for DAK.

## Files

- `limine.conf` — bootloader configuration used by the image pipeline.
- `limine-toolchain.lock` — pinned boot-toolchain inputs for repeatable builds.
- `build-iso.sh` — ISO assembly entry point.
- `build-release-iso.sh` — release-image assembly entry point.
- `test-qemu.sh` — QEMU-oriented image validation entry point.

## Evidence boundaries

A successful source check or ISO assembly does not by itself prove that the image boots on physical hardware. QEMU results, image integrity checks, and physical-device validation must be reported separately. These scripts must not flash firmware or write to a physical disk without an explicit, separately reviewed operation.

## Change discipline

Changes to boot configuration or toolchain pins must be reviewed together with the image workflow, kernel/boot contracts, release manifests, and documented target requirements. Keep tool versions pinned and record reproducible evidence for produced images.
