# Duck x86_64 bootable Stage 1 image

**Status:** experimental native kernel Stage 2 paging foundation, not a complete operating system.  
**Architecture:** x86_64, Limine protocol v12.11.1, BIOS and UEFI hybrid ISO.  
**Kernel ownership:** Dak owns the freestanding entry point, memory-map adapter, Boot Info validation, early physical-frame allocator and framebuffer/serial output. Limine is a separately licensed third-party bootloader.

## Firmware paths

The image starts a native Duck ELF kernel through Limine and supplies a deterministic `newc` initramfs as a named boot module. Early in the entry path, Duck disables maskable interrupts and installs an IDT for CPU exception vectors 0–31 using the active code selector. The entry point then validates protocol base revision 6, firmware identity, HHDM, executable physical/virtual base, framebuffer and memory map. It converts firmware memory regions to Dak Boot Info v1 and verifies that the kernel and framebuffer are covered by the expected reserved/MMIO ranges.

After that validation, the kernel initializes a native, freestanding, single-core bootstrap physical-frame allocator. It exposes only page-aligned 4 KiB frames from memory-map regions typed **USABLE**, excludes addresses below 1 MiB, allocates one frame and clears that frame through the Limine-provided HHDM mapping. Reserved, ACPI, MMIO and bad-memory ranges are never allocator inputs. The kernel emits the IDT-installed marker before processing firmware responses. It then reports available/allocated page counts and finally emits `DAK_BOOT_OK stage=1`. CPU exceptions are logged to COM1 with their vector, error code, RIP and (for page faults) CR2; when a 32-bit RGB framebuffer is available, a fatal banner is drawn before the kernel halts.

The current early allocator reuses released 4 KiB frames from a bounded free stack; it is still single-core and is not a buddy allocator. The page-table manager owns the PML4 and intermediate table pages it creates, while mapped data frames remain caller-owned. This is a native paging foundation, not yet a general virtual-memory manager.

## Early userspace image payload

The primary BIOS/UEFI ISO builder now creates a normalized root tree with `/bin`, `/sbin`, `/etc`, `/dev`, `/proc`, `/sys`, `/run`, `/tmp`, `/var/log`, `/home`, `/root`, `/usr/bin` and `/usr/sbin`. It copies the tracked init script and `etc/os-release`, fixes directory and executable modes, and emits `boot/initramfs.cpio` through the deterministic Python `newc` generator. `SOURCE_DATE_EPOCH` controls archive timestamps. A trusted static x86_64 BusyBox may be included by setting `BUSYBOX_STATIC`; the builder rejects a dynamic ELF interpreter.

The Limine entry passes this archive with module string `duck-initramfs`. Before the Stage 1 success marker, the kernel locates that module, rejects missing/duplicate/null or oversized payloads, and runs the bounded freestanding CPIO validator. BIOS and OVMF tests require the validation marker.

This is **payload integration and archive validation only**. The kernel does not yet extract the archive, mount a VFS, start PID 1, supervise services, launch user programs or start MORA. The current root tree intentionally does not pretend these runtime facilities exist.

DuckBoot validates the ELF64 x86-64 ET_EXEC header and all loadable segments before copying them to their declared physical ranges. It creates a kernel stack, an identity mapping for the transition code, an HHDM mapping and per-segment kernel mappings with W^X/NX permissions. It then normalizes the EFI memory map, validates DuckOS Boot Info v1, exits UEFI Boot Services with the exact map key and transfers to the kernel through DuckBoot handoff v1.

The kernel validates the handoff, initializes the early physical-frame allocator, clears one 4 KiB frame and emits:

    DUCKOS_BOOT_OK stage=1 loader=duckboot handoff=v1 frames=1

The OVMF test requires the loader=duckboot field, so a Limine boot cannot masquerade as a successful DuckBoot run.

### Legacy BIOS — Limine fallback

The BIOS route still loads boot/duckos-limine.elf through pinned Limine v12.11.1. It validates Limine responses, adapts them to Boot Info v1, initializes the same early physical-frame allocator and emits the existing DUCKOS_BOOT_OK stage=1 marker.

A first-party BIOS Stage 1/Stage 2 implementation is not yet present. Limine remains in the image until the native BIOS route is independently implemented and verified.

## Kernel boundary

Both entry routes lead to the same bounded Stage 1 memory foundation, but use different firmware contracts:

- The BIOS fallback receives Limine protocol responses and adapts them to Boot Info v1.
- DuckBoot UEFI produces DuckBoot handoff v1 plus Boot Info v1 directly; the DuckBoot kernel entry does not include Limine request sections.

Boot Info v1 contains fixed-width fields and a separately supplied memory map. The DuckBoot envelope contains the mapped virtual addresses and HHDM metadata required by the x86-64 kernel entry.

The allocator remains monotonic and single-core. It exposes only page-aligned 4 KiB frames from validated USABLE regions, excludes addresses below 1 MiB, allocates one frame and clears that frame. It does not free pages, build page tables after boot, reclaim regions or provide a heap.

The existing .rpr files remain Reaper policy/reference material. The freestanding platform entry bridge is C11 because the current Reaper native compiler is not yet a freestanding kernel compiler; no claim is made that Reaper currently compiles the kernel.

## Build

On Linux x86_64 install GCC, binutils, Clang, lld-link, dosfstools, mtools, curl, tar, xorriso and sha256sum.

    boot/build-iso.sh

The script downloads the pinned Limine binary release, checks its SHA-256 before use, compiles the freestanding Dak kernel, IDT gate builder, exception entry stubs and allocator, validates the ELF class/architecture/request section, creates a hybrid BIOS/UEFI ISO and writes a SHA-256 sidecar.

    boot/build-iso.sh --work-dir build/dakos-boot --output build/Dak-Stage1-x86_64.iso

CMake preset integration (CMake 3.21+ on Linux x86-64):

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --target dakos-boot-iso
    ctest --test-dir build --output-on-failure

## Verify in QEMU

Install qemu-system-x86 and OVMF firmware, then run:

    boot/test-qemu.sh --iso build/Dak-Stage1-x86_64.iso --ovmf-code /usr/share/OVMF/OVMF_CODE.fd --ovmf-vars /usr/share/OVMF/OVMF_VARS.fd

The test boots through BIOS and UEFI and requires the IDT-installed marker, `initramfs=newc-validated`, and `DAK_BOOT_OK stage=1` in the serial log. This verifies that `lidt` was reached; it does not inject a fault to exercise every exception handler. The kernel halts after the marker by design; QEMU is stopped by the test timeout.

GitHub Actions builds the same ISO, runs Boot Info, frame-allocator and IDT CTests, boots the image in BIOS and OVMF UEFI, and uploads the ISO, checksum, serial logs and build-evidence manifest.

## Deliberate limits

The host-testable Boot Info, frame allocator, IDT descriptor and `newc` initramfs validator contracts are compiled by CMake and run through CTest. The IDT tests verify descriptor size/offsets, a full 64-bit handler round trip, IST bounds and exact exception-frame offsets. The host-testable allocator accepts only a sorted, non-overlapping memory map with bounded region count and non-overflowing ranges. It checks page alignment and arithmetic, trims partial pages, respects a caller-supplied minimum physical address, allocates contiguous runs with power-of-two alignment, skips all non-USABLE regions and reports exhaustion. Release validates that the full range belongs to allocated memory, rejects foreign and double frees, supports partial releases and coalesces adjacent free ranges. Tests cover reserved gaps, alignment, address clamping, malformed/overlapping/overflowing maps, contiguous allocation, reuse, partial release and double-free rejection.

The kernel uses the same allocator source compiled with freestanding x86_64 flags and no hosted runtime dependency.

## Pinned third-party input and attribution

The build pins Limine v12.11.1 binary archive by SHA-256 in boot/limine-toolchain.lock. The protocol header is a byte-for-byte copy of limine-protocol/include/limine.h, pinned to the protocol repository commit recorded in the lock file. Its upstream SPDX 0BSD notice is retained. The Limine COPYING terms are placed inside the ISO.

Upstream references: https://github.com/Limine-Bootloader/limine-protocol/blob/trunk/PROTOCOL.md ; https://github.com/Limine-Bootloader/Limine/blob/v12.11.1/INSTALL.md ; https://github.com/Limine-Bootloader/Limine/blob/v12.11.1/USAGE.md

## Verified Stage 1 build

GitHub Actions run [45527148367](https://github.com/Ivan-VHS/Dak/actions/runs/45527148367) passed the host contracts, freestanding ELF/ISO build and QEMU BIOS plus OVMF UEFI tests. Both serial logs contain exactly one `DAK_BOOT_OK stage=1` marker. The ISO is 4,376,576 bytes; SHA-256: `7b5bb3c29c0eeeb13b6e0a4514c15fe7df941969353287dac8d225f741f054f7`.

Observed emulator memory:
- BIOS: 18 map regions, 65,061 allocatable 4 KiB pages, one page allocated and cleared at physical address `0x00100000`.
- UEFI: 32 map regions, 53,041 allocatable 4 KiB pages, one page allocated and cleared at physical address `0x00100000`.

These figures describe the QEMU configurations in that workflow, not a minimum hardware requirement or a promise for every machine.

## Deliberate Stage 1 limits

This image now has a bounded single-core physical-frame allocate/free path, but it does not yet provide a page-table manager, virtual-memory heap or address-space isolation; an owned GDT/TSS/IST stack, PIC/APIC, timer/IRQ routing or preemptive context switching; processes, threads, syscalls, user mode, scheduler execution or IPC runtime; ACPI/PCI/USB drivers, DMA or production driver manager; archive extraction, VFS/filesystem mounting, PID 1, init/service supervisor, package manager or persistence; native Mora compositor, window manager, GPU acceleration, audio stack or user applications; Secure Boot signing/enrolment, authenticated updates, rollback, installer or production recovery.

It is not tested on physical hardware. The current QEMU BIOS/UEFI tests prove only the declared x86_64 firmware path in the emulator. No blanket device or laptop compatibility claim is made.

## Optional external boot-menu entries

The pinned Limine menu can expose other already-installed boot entries without replacing the DuckOS entry. Add exact UEFI firmware entry descriptions or explicit BIOS disk/partition targets when building the ISO:

```sh
boot/build-iso.sh --efi-entry "Windows Boot Manager" --efi-entry "rEFInd"
boot/build-iso.sh --bios-target 1:0 --bios-target 2:1
```

UEFI entry names are matched against existing firmware Boot#### descriptions. BIOS drive numbers are 1-based; partition 0 selects the whole disk/MBR. Targets are supplied by the operator; the build does not scan NVRAM or physical disks. The renderer rejects malformed/duplicate targets and keeps the existing DuckOS menu entry as the default. The same options are forwarded by `boot/build-release-iso.sh`.

See [desktop and boot target profiles](PLATFORM_PROFILES.md) for all 20 classified entries, switching policy, non-equivalent tools and implementation boundaries. The external menu is a build-time Limine feature; no firmware flashing, loader installation, disk rewrite or Secure Boot guarantee is performed.
