# DAK Virtualization Lab v1

**Status:** integrated in the feature branch; host runtime installation and real guest boots remain external verification gates.  
**Host UI:** MORA native desktop → Virtualization Lab.  
**Controller:** `release/bin/dak-vmctl`.  
**System emulator:** QEMU System Emulator.  
**Android runtime:** Android Emulator with an existing AVD.

## Purpose and boundary

The Virtualization Lab boots a complete guest machine with virtual CPU, RAM, firmware, display, input, storage, random-number device and optional networking. It is a host-side testing tool; it does not make the experimental DAK kernel a complete operating system.

QEMU is used for generic PC and ARM system guests. Android uses Google's Android Emulator and an already-created Android Virtual Device (AVD), because Android Emulator includes Android-specific device profiles and system images. The Android companion project under `mobile-dak/android` is not itself an Android system image.

The first release deliberately does not bundle QEMU or Android SDK files into DAK. Install those external runtimes on the host using their official distribution channels. The repository has no root licensing grant, so this integration invokes installed third-party executables rather than copying their code into DAK.

## Guest profiles

| Profile | Emulated board | Main devices | Boot source |
|---|---|---|---|
| PC x86-64 | Q35 | VirtIO VGA, keyboard, tablet, RNG, optional VirtIO block and NAT NIC | ISO / optional QCOW2 disk |
| ARM64 | QEMU `virt` | VirtIO GPU over PCIe, VirtIO keyboard/tablet/RNG, optional VirtIO block and NAT NIC, boot-indexed SCSI CD-ROM | ARM64 ISO + matching UEFI firmware |
| Android | Android AVD | Android Emulator device definition and Android system image | Existing AVD |

For ARM64, choose firmware built for the selected AArch64 virtual machine (for example, an AAVMF/EDK2 AArch64 firmware image). The firmware must match the architecture of the guest. The ARM profile attaches the ISO through a VirtIO-SCSI controller and gives its CD-ROM `bootindex=1`; the `virt` board does not provide a default display device, so the profile explicitly enables `virtio-gpu-pci`. A PC x86-64 ISO is not converted to ARM64 by the VM manager.

The QEMU video device is a virtual VirtIO device. This release does not do physical GPU passthrough, USB passthrough, host-folder sharing, block-device passthrough, or driver installation. The guest cannot directly control the host's physical hardware through this interface.

## Acceleration

- `--accel auto` prefers the host hypervisor for a matching host/guest architecture and falls back to QEMU TCG when the preferred accelerator cannot initialize.
- `--accel tcg` selects software CPU emulation. It supports cross-architecture tests but is slower.
- `--accel hardware` requires a supported same-architecture host/guest pair and fails rather than silently switching to software.

Expected host accelerators are WHPX on Windows (x86-64 and recent Windows 11 ARM64 builds), KVM on Linux, and Hypervisor.Framework (HVF) on macOS. These require host OS support and enabled CPU virtualization. Hardware acceleration is not assumed merely because a CPU advertises virtualization instructions.

## Installation

### Windows

1. Install a QEMU Windows build from the [official QEMU download page](https://www.qemu.org/download/#windows) or a trusted package manager.
2. Ensure the QEMU directory containing `qemu-system-x86_64.exe`, `qemu-system-aarch64.exe`, and `qemu-img.exe` is on `PATH`.
3. For Android, install Android Studio or the Android SDK Command-line Tools, then install **Android Emulator** and at least one Android system image in SDK Manager.
4. Create an AVD using Device Manager. Choose a system-image ABI matching the host architecture to get hardware acceleration: x86-64 images on x86-64 hosts, ARM64 images on ARM64 hosts. Cross-architecture Android AVDs may not be hardware accelerated. The controller can discover the emulator under `ANDROID_SDK_ROOT`, `ANDROID_HOME`, the usual Windows local SDK folder, or `PATH`.

For WHPX acceleration on Windows ARM64, QEMU currently documents Windows 11 24H2 with the April 2025 optional updates or May 2025 security update as the minimum supported release. On all Windows hosts, run `emulator -accel-check` from the Android SDK emulator directory to check Android Emulator acceleration; WHPX must be available and hardware virtualization must be enabled in firmware/Windows. The VM manager does not change UEFI settings, enable Windows features, or reboot the host.

### Linux

Install QEMU system targets and image utilities from the distribution package manager. For KVM acceleration, install/enable KVM and give the user access to `/dev/kvm`. Android Emulator requires an installed Android SDK and a compatible AVD.

### macOS

Install QEMU using the official QEMU distribution channel or Homebrew. Install Android Emulator and an AVD through Android Studio/SDK Manager when Android testing is needed.

## Build

From the repository root:

```sh
cmake -S desktop-native -B build/desktop -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/desktop --parallel 2
ctest --test-dir build/desktop --output-on-failure
```

The build produces:

- `duckos-desktop` — native MORA host desktop;
- `dak-vmctl` — shell-free VM process controller;
- `dak-virtualization-core` — C11 QEMU argument/profile builder;
- `dak-virtualization-tests` — profile validation tests.

In packaged Windows builds, `dak-vmctl.exe` is placed next to `duckos-desktop.exe`. QEMU and Android Emulator remain separately installed runtime dependencies.

## Use the native Virtualization Lab

Open **MORA → Virtualization Lab**.

For a PC guest, select the x86-64 or ARM64 profile, choose a boot ISO, set RAM/vCPU and acceleration, then attach an existing QCOW2 disk or create a new one from the panel. For ARM64, choose a matching UEFI firmware file.

For Android, select **Android AVD**, refresh the list and choose an existing virtual device. If the SDK is not on `PATH`, set `ANDROID_SDK_ROOT` or `ANDROID_HOME` before launching MORA.

## CLI

Check installed runtimes:

```sh
dak-vmctl doctor
```

Create a new 32 GiB virtual disk (the command refuses to overwrite an existing file):

```sh
dak-vmctl create-disk --path ./test-disk.qcow2 --size 32G
```

Boot a PC ISO in non-persistent test mode:

```sh
dak-vmctl launch --guest x86_64 --iso ./guest.iso --disk ./test-disk.qcow2 --ram 4096 --cpus 4 --accel auto
```

Use software emulation, including cross-architecture x86-64-on-ARM or ARM64-on-x86 tests:

```sh
dak-vmctl launch --guest arm64 --iso ./arm64-guest.iso --firmware ./AAVMF_CODE.fd --accel tcg
```

The ARM example needs a valid ARM64 ISO and a matching AArch64 firmware image. The x86 ISO example does not require UEFI by default; QEMU's PC firmware is used unless an explicit firmware is selected.

List Android virtual devices and start one:

```sh
dak-vmctl android-list
dak-vmctl android --avd Pixel_8_API_35
```

The default Android AVD run is read-only and throws away guest-disk changes on exit. To retain changes:

```sh
dak-vmctl android --avd Pixel_8_API_35 --persistent
```

To reset Android's user-data partition to the AVD's initial data image before booting (this removes installed apps and user settings):

```sh
dak-vmctl android --avd Pixel_8_API_35 --wipe-data
```

## Test-mode semantics

### QEMU

Test mode is the default. QEMU receives `-snapshot`, so writes made by the guest are placed in a temporary overlay rather than committed to the selected QCOW2 base image. The original virtual disk remains unchanged when the VM exits. Use `--persistent` only when you intentionally want guest writes to be retained.

Networking is disabled by default. `--network` enables QEMU user-mode NAT networking; this is not bridged LAN access. No host folders or physical devices are attached. A VM is not a guarantee against emulator vulnerabilities: keep QEMU/Android Emulator updated and do not treat this host-side integration as a security boundary for hostile images.

### Android AVD

Android Emulator starts with `-no-snapshot` to force a cold boot. By default, it also receives `-read-only`, which makes the guest disk changes disposable when the session exits. The **Persist Android changes** control disables read-only mode and keeps the AVD's normal persistent state. The **Reset userdata** control instead adds `-wipe-data` after explicit confirmation; it resets the AVD's user-data partition to its initial state, removing installed apps and settings. It does not erase the AVD's emulated SD-card image. The reset is intentionally a persistent baseline reset, after which future default sessions again run read-only. Android Emulator documents `-read-only` for concurrent AVD sessions and discard-on-exit virtual-disk changes; verify availability with the installed Emulator version.

Android Emulator has its own networking behavior. The QEMU network checkbox does not control Android Emulator networking.

## DAK boot status

The existing DAK bootable image is an experimental x86-64 early-boot target. The current kernel initializes its boot-stage structures and stops; it does not yet start a full desktop user session. Running the available DAK image in this VM therefore tests the implemented boot path, not a complete daily-driver OS. The existing Stage 1 QEMU smoke test remains a separate narrow boot check.

The Android companion shell and mobile PWA are not bootable mobile operating systems. To test Android, use an Android AVD with an Android system image. To test another ARM64 OS, use a bootable ARM64 image and suitable firmware. iOS Simulator is not integrated.

## Verification scope and remaining work

The C11 unit tests verify generated x86-64 and ARM64 QEMU profiles, required virtual devices, isolated defaults, acceleration selection and invalid configuration rejection. CTest also exercises the VM CLI help and invalid-guest paths.

These tests do not prove that a third-party QEMU binary is installed, that WHPX/KVM/HVF is enabled, or that a specific guest ISO reaches a login screen. Those require host-side runtime and image validation. Cuttlefish is a potential next-stage Android full-system/AOSP CI adapter on Linux/KVM; it is not part of v1.
