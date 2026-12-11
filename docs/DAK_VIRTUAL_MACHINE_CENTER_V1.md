# DAK Virtual Machine Center v1

## Execution boundary

The Virtual Machine Center is a host-side user-space service integrated into the Mora native desktop and exposed through the dak-vm command. It manages full-system desktop and mobile-image guests through QEMU System Emulation, and Android phone/tablet guests through the Android Emulator and Android Virtual Devices (AVDs) already installed in the Android SDK.

This is not a DAK-kernel hypervisor. The current DAK Stage 1 kernel is not yet a complete process environment. QEMU and Android Emulator run as host processes; they are not linked into the freestanding kernel.

QEMU User Mode (for example, qemu-x86_64 running a foreign ELF process) is not a full-system VM. This manager uses qemu-system-x86_64 and qemu-system-aarch64.

## Backends

| Guest | Backend | Image and lifecycle |
|---|---|---|
| Linux, Windows, BSD and other x86_64 guests | QEMU System x86_64 | User-provided ISO, managed qcow2 disk, optional UEFI |
| Linux, BSD, Android-x86 and other AArch64 guests | QEMU System AArch64 | User-provided compatible installation image, managed qcow2 disk, optional UEFI |
| Android phone/tablet | Android Emulator | Existing Android Studio AVD and SDK system image; data remains owned by the Android SDK |

Android AVD is the preferred mobile-OS route. An Android-x86 or AArch64 installation ISO can also be booted as a QEMU guest, but it is not the same thing as an Android Emulator AVD. Create AVDs and install system images in Android Studio Device Manager or with official Android SDK tools. DAK does not bundle or silently download system images. On Linux and macOS, the manager prefers the current Android CLI `android emulator` interface; on Windows, it uses the SDK Emulator fallback because Google's current Android CLI documentation marks the emulator subcommand as disabled on Windows.

## Install host tools

Install the DAK package and inspect the host:

    python -m pip install -e .
    dak-vm doctor

Install QEMU separately from an official distribution package. The QEMU download page lists stable releases and platform routes. Windows users can use official installers or MSYS2; Linux users should install their distribution's QEMU System and QEMU utilities packages; macOS users can install the qemu Homebrew package.

The manager requires both an architecture-specific QEMU System binary and qemu-img. doctor reports which binaries are discoverable on PATH.

For Android, install Android Studio, Android SDK Platform Tools and Android Emulator. Create a phone or tablet AVD in Device Manager and install a matching system image. On Linux/macOS, install the current Android CLI as documented by Google and keep its `android` command on PATH; on Windows, the adapter uses the SDK `emulator` and `adb` tools. dak-vm android-list only enumerates AVDs already present. Configure the device RAM and processor core count in Device Manager; Android 17 / API 37 phone AVDs require at least 4 GiB of VM RAM. The manager leaves those AVD hardware settings intact rather than overriding them at launch.

## Desktop guest: create, install and run

Create a managed qcow2 disk and profile:

    dak-vm create linux-lab --guest-os linux --architecture x86_64 --memory-mb 8192 --cpus 4 --disk-gb 64

Start the guest from a local installer ISO. Use --persistent during installation so the installer writes into the managed disk:

    dak-vm start linux-lab --iso /path/to/linux-installer.iso --persistent

Complete installation in the QEMU display window and shut down the guest. Then mark the OS installation complete:

    dak-vm mark-installed linux-lab

Start the installed guest:

    dak-vm start linux-lab --persistent

Stop a running guest:

    dak-vm stop linux-lab

The same flow works for compatible Windows, BSD or Android installation media. The user selects the local ISO. DAK never fetches an installer or licence key.

### Persistence and snapshot mode

Persistent disk writes are opt-in per launch. Without --persistent, DAK creates a temporary qcow2 copy-on-write overlay over the managed base disk and boots the overlay. Writes made in that session are discarded when the overlay is cleaned up; the base disk remains unchanged. This mode is useful for testing an image without changing the installed OS.

Use --persistent whenever OS updates, installed applications, user files or installer changes must survive shutdown. In Mora, “Install OS from ISO” always uses persistent disk mode; “Start VM” follows the snapshot/persistent checkbox.

Snapshot mode uses a separate qcow2 overlay, not QEMU's global -snapshot switch, because QEMU documents that the global switch is incompatible with -blockdev. The overlay is removed after a verified stop or cleaned up on the next start after DAK detects that the prior QEMU process has exited. If the host crashes, an overlay may remain until that cleanup runs.

### UEFI firmware

If the guest requires UEFI, pass both the firmware code image and a variables template:

    dak-vm start linux-lab --persistent --uefi-code /path/to/OVMF_CODE.fd --uefi-vars /path/to/OVMF_VARS.fd

The manager copies the variables template into the VM's private directory before launch, so QEMU does not write into the shared template. Firmware binaries are provided by the host package or user; they are not bundled.

### Acceleration

--acceleration auto selects an accelerator only when the QEMU build reports it and host architecture matches guest architecture:

- Linux: KVM when /dev/kvm is accessible; otherwise TCG software emulation.
- Windows: WHPX when the installed QEMU build reports it; otherwise TCG.
- macOS: HVF when the installed QEMU build reports it; otherwise TCG.
- Cross-architecture guests: TCG.

On Windows, WHPX must be enabled in Windows Features and hardware virtualization enabled in firmware. On Linux, KVM device permissions and CPU virtualization extensions are required. Android Emulator also needs a usable host hypervisor for accelerated x86_64 AVDs; without it, operation may be much slower or unavailable for a given system image.

## Android mobile OS: AVD

Create a device and install a system image in Android Studio Device Manager, then use:

    dak-vm android-list
    dak-vm android-start --avd Pixel_8_API_35
    dak-vm android-start --avd Pixel_8_API_35 --headless --cold
    adb devices
    dak-vm android-stop --serial emulator-5554

Replace the sample AVD name and serial with values returned by local Android tools. The serial is validated before a stop command is invoked. On Linux/macOS, DAK starts the current Android CLI in a detached worker; that CLI waits until the AVD is ready and records its output in the DAK log. The Windows fallback starts the SDK Emulator process and uses adb emu kill. Android CLI telemetry is disabled for the manager commands. Android Emulator networking follows the selected AVD/emulator configuration and is separate from the QEMU guest-network switch.

## Network and host safety

- QEMU networking is disabled by default (-nic none).
- --network enables QEMU user-mode NAT only. No bridged interface, inbound port forwarding or host-network reconfiguration is created.
- No automatic package installation, driver installation, kernel-module loading, guest image download, firmware replacement or elevated command is performed.
- QEMU and Android Emulator start with explicit argument arrays and shell execution disabled.
- VM names, resource limits, local image files, managed disk paths and AVD names are validated.
- stop verifies the recorded PID against the QEMU executable, VM name and managed disk before sending a signal. If process identity cannot be checked, it fails closed and leaves VM files untouched.
- Logs and process metadata remain in the per-VM directory under the user's DAK VM store.

## CLI

    dak-vm doctor
    dak-vm list
    dak-vm create NAME [--guest-os linux|windows|bsd|android|other] [--architecture x86_64|aarch64]
    dak-vm plan NAME [--iso PATH] [--network|--no-network] [--persistent]
    dak-vm start NAME [--iso PATH] [--network|--no-network] [--persistent]
    dak-vm mark-installed NAME
    dak-vm stop NAME
    dak-vm android-list
    dak-vm android-start --avd AVD_NAME [--headless] [--cold]
    dak-vm android-stop --serial emulator-5554

Set DAK_VM_HOME to relocate the VM store. Profiles use the versioned dak.vm-profile.v1 contract. The C11 dak_vm_config ABI validator and Python profile validator apply the same resource limits and are covered by their respective CTest and Python unit tests; the host CLI currently performs its admission checks in Python.

## v1 limitations

- This is a host-side VM manager, not a type-1 hypervisor or DAK kernel subsystem.
- A guest OS ISO, Windows licence, Android SDK and Android system images are not distributed by this repository.
- PCI/GPU passthrough, 3D GPU acceleration policy, USB-device passthrough, shared host folders, virtual TPM, sound routing, live migration and multi-host networking are not exposed in v1.
- QEMU guest start, Android AVD boot, acceleration and native Mora window need verification on the target computer. GitHub CI cannot prove that the user's host has QEMU/Android SDK installed or firmware acceleration enabled.

## Verification boundary

The branch includes a C11 resource/configuration validator and CTest, Python unit tests for QEMU planning, qcow2 overlay creation, direct process launch, stale PID cleanup, fail-closed stopping and Android AVD discovery/launch, plus a JSON profile schema and Mora catalog contract test.

A local build and real guest boot were not run in the GitHub editing session because no local source checkout or host virtualization hardware was available.
