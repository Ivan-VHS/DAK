# Duck Deployment Center v1

**Owner:** DAK repository  
**Surface:** Mora native Qt 6 / C++20  
**Scope:** host-side deployment, firmware boot selection, build-catalog inspection and per-user package staging  
**Maturity:** native host UI and bounded metadata model; hardware-dependent operations require a Linux UEFI Live environment

## What this adds

The Deployment Center is a native system module inside the existing **DAK System** application, opened from the System Center overview backed by desktop-native/src/deployment_center_dialog.* and desktop-native/src/deployment_center_model.*. It groups the existing installation and boot tools without creating a second disk-writing implementation.

The four pages have deliberately different authority:

| Page | Capability | Side effects |
|---|---|---|
| Overview | Reports repository boot inputs, installer source and the host session | Read-only |
| Install & Repair | Starts the existing duck-installer entry point and opens local build documentation | Launches the existing installer; that application owns its separate confirmation and disk transaction |
| Startup | Reads UEFI entries through efibootmgr -v; can request one selected entry for the next boot | On Linux UEFI only, requests efibootmgr --bootnext XXXX through pkexec after a fresh inventory and explicit confirmation |
| Packages | Inspects .ivhs-package-manager/catalog.json and operates the existing dakpkg store in a per-user staging root | Build metadata is read-only; local package archives can be installed, verified and removed without privilege escalation or writes to the live OS root |

The appearance uses native Qt painting, translucent material layers, edge highlights, gradients and drop shadows. It does not embed HTML, CSS, JavaScript, a browser engine or remote assets. The material effect is a native layered-glass treatment; it does not claim that the host compositor exposes a backdrop-blur API.

## Existing components reused

- boot/limine.conf, boot/limine-toolchain.lock, boot/build-iso.sh and boot/test-qemu.sh remain the source of truth for the experimental x86-64 BIOS/UEFI image.
- tools/installer/duck_installer_backend.py remains the only disk installation backend. Its reviewed plan checks stable device identity, unallocated space, mounted/removable/read-only state, a separate backup drive and partition-map revalidation before the first target write.
- tools/installer/duck_installer_gui.py remains the Live installer UI. The Deployment Center only launches its installed wrapper.
- .ivhs-package-manager/catalog.json remains a development/build catalog. A CMake target is not an installable binary package, and this page does not turn build metadata into privileged package installation.

## Firmware switching rules

The Startup page is intentionally narrow:

1. It is enabled only when the host is Linux, /sys/firmware/efi exists, and efibootmgr is available.
2. The parser accepts only Boot#### identifiers with exactly four hexadecimal digits. It bounds output to 1 MiB and 4,096 lines, limits labels, and ignores malformed or duplicate entries.
3. Before a request, the UI reads the firmware inventory again and verifies that the same identifier and label still exist.
4. The user confirms the exact entry. The request uses an argument vector, not a shell command. Both pkexec and efibootmgr must resolve to root-owned, non-group/world-writable binaries inside /usr/bin, /usr/sbin, /bin or /sbin; a user-controlled PATH executable is never launched as root.
5. Only BootNext is touched. BootOrder is not reordered, other boot entries are not deleted and no partition or firmware loader file is written.

If pkexec, the firmware interface or a current boot inventory is missing, the action stays disabled or fails closed. BIOS, Windows and non-UEFI hosts remain inspection-only. A default-OS selector, BootOrder editor and EFI entry creation are not part of this version.

## Package-manager boundary

The Packages view has two tabs:

- **Build Catalog** validates schema v1, bounded entry count, unique package identifiers, required names/types, and repository-relative build source paths. It displays CMake/build metadata only; it never executes build recipes.
- **Local Package Store** invokes the existing native/pkg/dakpkg.py command through an explicit Python executable and QProcess argument vector (no shell). It supports list, local archive install, per-package hash verification and removal.

The package store root is inside the current user's application data directory (a private `package-root`). It is not `/`, does not use pkexec/sudo, and does not modify the installed operating system. The CLI backend rejects traversal, duplicate archive entries, links and special files, verifies the manifest's complete file set and SHA-256 digests, stages extracted files and atomically publishes the version directory.

**Trust boundary:** SHA-256 is an integrity check, not publisher authentication. The repository explicitly documents that signed repository metadata, key rotation, dependency resolution/version constraints, rollback policy and service activation are not implemented. Do not install untrusted archives and do not use this user-space prototype as a privileged system update manager.

The repository does not yet have a complete signed binary repository plus target-root transaction service for the kernel OS. A real install manager still needs:
- a versioned package manifest and trust root;
- signed artifact verification and hash enforcement;
- dependency solving against the installed package database;
- capability and file-ownership checks;
- a staged target-root operation with durable transaction journal;
- atomic commit, rollback and crash recovery;
- a kernel/user-space service boundary and explicit privilege broker.

Until those exist, the page is an inventory, not an installer.

## Why this is not yet a daily-use kernel desktop

The repository's Stage 1 boot path can build a hybrid image and validate the bounded newc initramfs payload. The current kernel does not yet unpack the archive, mount the VFS or execute /init. That means there is no booted PID 1, complete process service, kernel-owned desktop IPC session or automatic Mora start in the Stage 1 path.

The host Qt shell and the kernel boot path are separate evidence tracks. A successful native Qt build, an ISO build, a Stage 1 QEMU marker or the Live installer does not prove that the DAK kernel can boot to a desktop and install itself to hardware.

## Required kernel and distribution milestones

The next complete vertical slices should land in this order, retaining the repository's freestanding/user-space boundary:

1. **Early userspace:** implement bounded newc extraction into an owned initramfs filesystem, reject invalid names/overlaps/unsafe types, and preserve the current archive size and entry-count limits.
2. **Mount and execution base:** allocator-backed VFS, rootfs and pseudo-filesystem mounts, ELF64 loader, address-space setup, process table, ring-3 entry and a tested syscall ABI.
3. **PID 1 and services:** launch /init from the kernel's process path, establish a reaper/supervisor, dependency ordering, bounded restart policy, logging, device discovery and orderly shutdown.
4. **Interactive hardware path:** qualify framebuffer/DRM or the chosen display ABI, input devices, storage, USB, networking, audio and power controls on the supported hardware profile.
5. **Kernel-owned desktop:** authenticated desktop IPC, session manager, compositor/window management, input/focus policy and a native Mora process. The desktop must run as a user process and recover cleanly if it exits.
6. **System package service:** implement the signed package format, dependency resolver and journaled target-root transaction described above; connect Mora's package page to that service only after it exists.
7. **Installer/recovery qualification:** connect the Live installer to the actual release rootfs and boot artifacts; retain existing OS entries, verify backup/rollback, create and validate the Duck EFI entry, and test interrupted power/write cases in disposable virtual disks.
8. **Release evidence:** build the reproducible ISO, verify hashes, run BIOS and UEFI QEMU paths, inject malformed initramfs and failed-install cases, then qualify physical UEFI hardware and USB media separately.

## Build and tests

The model is part of dak-desktop-core; the dialog is compiled into dak-desktop.

    cmake -S desktop-native -B build/desktop -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
    cmake --build build/desktop --parallel 2
    ctest --test-dir build/desktop --output-on-failure

The focused native-deployment-center-model test covers UEFI parsing, malformed/duplicate boot IDs, BootNext argument validation, stale-entry rejection, package-catalog bounds, duplicate IDs and path traversal. The existing dakpkg backend tests run with `python -m unittest discover -s native/tests -p 'test_duckpkg.py'`.

The tests use synthetic firmware output and metadata. They do not write to EFI variables, run pkexec, repartition disks, install packages, boot a VM or qualify physical hardware. Those tests must remain separate and use disposable targets.

## Manual Linux UEFI check

On a disposable Linux UEFI test machine with efibootmgr and pkexec installed:

1. Open Mora → Duck Deployment Center → Startup.
2. Refresh the inventory and compare it with sudo efibootmgr -v.
3. Select a known non-destructive test entry and confirm the exact entry ID and label.
4. Verify that only BootNext changed; BootOrder and all other entries must remain unchanged.
5. Reboot only when the test machine is safe to restart, then verify that firmware attempted the one-time entry.

Do not run this test on the user's primary machine merely to prove the UI works.
