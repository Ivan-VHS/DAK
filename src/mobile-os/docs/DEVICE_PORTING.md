# DAK Mobile OS — device porting and build plan

## 1. Select the reference phone before enabling firmware work

The first port requires an exact manufacturer, model, codename, SoC and supported firmware baseline. Prefer a device with:
- officially unlockable bootloader and a documented restore path;
- published kernel sources and a maintainable device tree;
- accessible vendor firmware/BSP and licensing provenance;
- working A/B or otherwise recoverable partition layout;
- community or vendor evidence for modem, GPU, camera, audio, Wi-Fi and Bluetooth bring-up.

No reference device is selected by this change. Do not issue flash commands or build a device image against a guessed codename.

### iPhone targets are a separate platform class

Do not apply the AOSP/GKI + Treble/Vendor BSP recipe to iPhone. Apple devices use a vendor-controlled Secure Boot chain and do not ship a generic Android BSP/HAL target. The DAK iPhone track has a separate read-only compatibility registry at [mobile-os/ios/README.md](../ios/README.md). It must not issue unlock, flash or partition operations and currently qualifies no persistent DAK boot target.

## 2. Build host

The uploaded engineering guide recommends Ubuntu 22.04/24.04 LTS, 16–32 CPU cores, at least 64 GB RAM (128 GB preferred for large parallel links) and 500 GB–1 TB NVMe workspace for a full platform source tree. Actual requirements depend on the selected platform release and device manifest.

Pin the repo manifest, toolchain versions, source revisions, vendor blob hashes and build environment. Store licenses and provenance for every vendor artifact.

## 3. Platform tree

A target port should eventually contain:
- `manifest/`: pinned multi-repository platform manifest;
- `device/<vendor>/<codename>/`: product makefiles, board configuration, partition and SELinux policy;
- `kernel/<vendor>/<chipset>/`: kernel source/configuration or qualified GKI modules;
- `vendor/<vendor>/<codename>/`: licensed device-specific proprietary interfaces/blobs;
- `mobile-os/`: DAK mobile policies, services, Mora Mobile integration, tests and release policy.

Do not copy arbitrary vendor blobs into source control without license/provenance review. Keep platform and vendor revision pins explicit.

## 4. Bring-up sequence

1. Verify host toolchain and manifest synchronization.
2. Build an untouched or minimally modified reference platform for the chosen device.
3. Boot it on the test device and establish serial/logcat/pstore evidence.
4. Verify display/touch, charging, suspend/resume, storage and basic input.
5. Verify modem calls/SMS/data, Wi-Fi, Bluetooth, GNSS, audio, sensors, camera and GPU individually.
6. Integrate DAK services behind stable framework/HAL interfaces.
7. Enable SELinux Enforcing for every DAK service; never ship permissive domains.
8. Configure release signing and AVB using protected release keys.
9. Validate A/B update and rollback from a recoverable test state.
10. Run platform compatibility, security, battery and physical regression tests.

## 5. Partitioning and update model

Prefer the device's supported A/B seamless-update design and dynamic partitions where the bootloader/vendor platform supports it. A target may use boot/init_boot/vendor_boot, dtbo, vbmeta, super (logical system/system_ext/product/vendor partitions), userdata and metadata, but the exact partition map is device-specific and must be read from the selected device sources.

The updater writes only the inactive slot, verifies payload and metadata, requests a reboot, then confirms the slot only after a health check. If the new slot fails, bootloader rollback/recovery must return to the previous known-good slot.

Production release requirements:
- signed boot and OS images;
- AVB chain and rollback index policy;
- encrypted user data and tested key recovery behavior;
- power-loss-safe update and health-check state machine;
- recovery image/path and documented rescue procedure;
- checksums, SBOM, source/provenance and release notes.

Never use disabled verity/verification flags or test keys for a production image. Destructive unlocking/formatting/flash operations are out of scope until the exact test device is selected and the user explicitly chooses that operation.

## 6. Verification record

Host C11 policy checks do not prove kernel boot or hardware support. Device-level evidence must identify the exact model/codename, bootloader state, image revision, test commands, logs, test suite version and outcome. CTS/VTS, SELinux denial review, pstore/ramoops, deep-sleep current, thermal behavior and radio reliability are release gates.
