# Duck boot-image pipeline

This document describes the implemented image pipeline for the Duck x86_64 bring-up target in this repository.

## Current deliverable and boundary

The pipeline produces build/native/DuckOS-x86_64.iso as a hybrid Limine BIOS/UEFI ISO. It contains:

- the freestanding x86_64 kernel ELF;
- the deterministic newc CPIO initramfs module;
- Limine BIOS and UEFI boot assets;
- the repository's native/boot/limine.conf.

The QEMU check boots the same ISO under legacy BIOS and OVMF UEFI, then checks the kernel's serial output for successful Limine handoff, CPIO archive validation and completion of the current early-kernel stage.

**This is a boot-test image, not an installable desktop distribution.** The current kernel validates and reports the initramfs module; it does not yet unpack it or launch PID 1. The repository does not yet provide a complete userspace, package-installed root filesystem, systemd session, installer, native storage stack or running MORA compositor inside the kernel. The ISO must not be described as a complete desktop OS or written to a physical disk as an installer.

## Pipeline stages

| Stage | Implementation | Status |
|---|---|---|
| prepare | Runner preflight, tool checks, disk-space threshold, fixed Limine release archive | Implemented |
| bootstrap | Distribution package bootstrap into rootfs | Not applicable to the current bring-up image |
| customize | Rootfs overlay, system services and user provisioning | Not applicable until a real userspace exists |
| kernel and initramfs | Clang/LLD kernel build and deterministic newc CPIO generation | Implemented |
| image and bootloader | Hybrid Limine BIOS/UEFI ISO through native/scripts/build-iso.sh | Implemented |
| verify | Static ISO inspection plus BIOS and UEFI QEMU serial smoke tests | Implemented |
| publish | SHA-256, toolchain manifest, GitHub Actions artifact, tag-based Release and GitHub build provenance | Implemented in workflow |

The pipeline deliberately does not mount a rootfs or run chroot, losetup, systemd-nspawn or policy-rc.d: the current image is assembled from an existing kernel ELF and CPIO module, so those privileged operations would add risk without doing useful work.

## Local build

On Ubuntu 24.04 or a compatible x86_64 Linux host, install:

    sudo apt-get update
    sudo apt-get install --no-install-recommends \
      clang lld make xorriso qemu-system-x86 ovmf python3 ca-certificates curl

Download the Limine binary release used by CI:

    mkdir -p "$HOME/.cache/duck/limine-12.11.3"
    curl --fail --location --retry 5 --retry-all-errors \
      https://github.com/Limine-Bootloader/Limine/releases/download/v12.11.3/limine-binary.tar.gz \
      --output "$HOME/.cache/duck/limine-12.11.3/limine-binary.tar.gz"
    echo "1bd3116e73f58024abd4b288e6045aa5b2b74a3be5326820c7b06a0a9a6d30e6  $HOME/.cache/duck/limine-12.11.3/limine-binary.tar.gz" | sha256sum -c -
    mkdir -p "$HOME/.cache/duck/limine-12.11.3/unpacked"
    tar -xzf "$HOME/.cache/duck/limine-12.11.3/limine-binary.tar.gz" \
      -C "$HOME/.cache/duck/limine-12.11.3/unpacked"

Set LIMINE_DIR to the directory containing limine-bios.sys, and LIMINE_TOOL to the executable limine host utility from that release. The host utility can be built from the extracted binary-release source with make when needed.

    export LIMINE_DIR="/path/to/limine-assets"
    export LIMINE_TOOL="/path/to/limine"
    export SOURCE_DATE_EPOCH="$(git log -1 --format=%ct)"
    export TZ=UTC
    export LC_ALL=C

    bash native/scripts/00-preflight.sh
    make -C native iso
    bash native/scripts/50-verify-qemu.sh build/native/DuckOS-x86_64.iso

The QEMU test requires /usr/share/OVMF/OVMF_CODE_4M.fd and /usr/share/OVMF/OVMF_VARS_4M.fd by default. Override them using OVMF_CODE and OVMF_VARS if your distribution stores the firmware elsewhere.

## GitHub Actions

.github/workflows/build-boot-image.yml builds on pull requests and pushes to main, and publishes a Release for tags matching duck-v*.

A successful build uploads:

- DuckOS-x86_64.iso;
- SHA256SUMS;
- BUILD-MANIFEST.txt;
- TOOLCHAIN-PACKAGES.txt.

On a duck-v* tag, GitHub Actions also generates a Sigstore-backed build provenance attestation and attaches the image and verification files to the GitHub Release. This workflow is intended for the public repository with artifact attestations enabled.

Verify the release checksum after download:

    sha256sum -c SHA256SUMS

Verify the provenance with GitHub CLI:

    gh attestation verify DuckOS-x86_64.iso --repo Ivan-VHS/DAK

## Reproducibility model

The pipeline sets SOURCE_DATE_EPOCH to the source commit timestamp and normalizes the staging-tree timestamps before invoking xorriso. The existing initramfs generator sorts paths and writes a fixed timestamp into all newc entries. Limine is pinned to v12.11.3 and its binary release archive is SHA-256 checked before extraction.

The workflow records the exact installed host package versions in TOOLCHAIN-PACKAGES.txt. This is deterministic timestamping and dependency identification, but it is not yet a hermetic bit-for-bit reproducibility guarantee across different Ubuntu runner snapshots: the hosted runner image and APT package repository continue to evolve. Exact cross-runner reproduction requires a separately pinned build container or immutable package snapshot.

## Failure diagnosis

- **LIMINE_DIR or asset missing:** verify the extracted binary release contains limine-bios.sys, limine-bios-cd.bin, limine-uefi-cd.bin and BOOTX64.EFI.
- **LIMINE_TOOL missing:** build the host utility in the extracted Limine binary-release directory and point LIMINE_TOOL at the executable.
- **No space left:** inspect df -h; preflight requires at least 4 GiB free. The current kernel image is small and does not need a rootfs-sized disk reclamation step.
- **BIOS test times out:** inspect the bios.serial.log content emitted by the verification script; check Limine assets, limine.conf and BIOS boot support.
- **UEFI test times out:** inspect the QEMU log and check that the 4 MiB OVMF CODE and VARS files match. The test uses an isolated copy of VARS.
- **Initramfs validation fails:** rebuild with SOURCE_DATE_EPOCH set and inspect native/initramfs/mkinitramfs.py and the first module configured by native/boot/limine.conf.
- **Kernel stage marker is absent:** this smoke test proves only the current early-boot contract. It does not wait for systemd, multi-user.target or a graphical session because those are not yet part of this kernel's execution path.

## Extension gates

Only add rootfs-overlay/, package manifests, first-boot provisioning, systemd services, squashfs/OverlayFS, UKIs, disk images or an installer after a kernel/userspace milestone can actually mount and launch that environment. Each new boot contract must gain its own QEMU assertion before being advertised as implemented.
