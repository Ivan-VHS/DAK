# DAK native platform

The `native/` tree contains the early x86-64 kernel bring-up track, host user-space services and a C++ Windows compatibility utility. It is distinct from the Qt 6 host-native Mora application and from the legacy browser reference preview.

## Build targets

From the repository root:

~~~sh
make -C native kernel initramfs test services-test
make -C native compat-test
~~~

The kernel uses Clang/LLD. The Windows compatibility tool requires CMake 3.20+ and a C++20 compiler. The Wine runner requires a POSIX host and a separately installed Wine build. The Wayland compositor prototype requires wlroots 0.19 and Wayland development headers. ISO staging additionally requires the Limine BIOS/UEFI assets and xorriso.

## Current subsystem status

| Subsystem | State | Boundary |
|---|---|---|
| Kernel | Early bring-up | Freestanding x86-64 ELF, Limine handoff, serial output, memory-map summary, framebuffer pattern and linked C11 BAV core; no complete process model or enforcement broker |
| Bootloader | External dependency integrated | Limine config and ISO staging; Limine is not a DAK-owned fork |
| initramfs | Builder implemented | Deterministic newc CPIO generator and early init script; kernel does not yet unpack it or launch PID 1 |
| Wayland compositor | Prototype | wlroots renderer/output path and xdg-shell globals; input seat, focus and desktop policy remain unfinished |
| Package manager | Local prototype | SHA-256 checked, traversal-safe staged package store; no kernel-backed package authority |
| Driver ABI | Contract only | Versioned C header; no kernel module loader or completed device model |
| GPU acceleration | Host integration only | Host-side Mesa/EGL path; no GPU driver or DRM subsystem in the DAK kernel |
| AI sandbox | Linux host wrapper | Bubblewrap namespaces and resource limits; not a DAK kernel security boundary |
| Installer image | Build pipeline | Hybrid BIOS/UEFI ISO staging; it does not install a complete desktop OS |

## Kernel boundary

The current kernel validates the Limine handoff, initializes a serial console and fixed-capacity C11 security event/risk engine, reports bootloader information, HHDM offset, usable RAM and boot modules, and paints the supplied 32-bit RGB framebuffer. The verified Stage 1 path then halts safely.

The security API is linked into the freestanding kernel image and initialized, but there are no complete process/filesystem/network/driver callbacks for live events and no privileged enforcement broker.

Not yet implemented as a complete kernel subsystem: owned GDT/IDT lifecycle across CPUs, APIC/interrupt routing, reusable physical/virtual memory management, SMP startup, scheduler, syscall boundary, process loader, VFS, filesystem drivers, PCI/USB enumeration, storage/network stack, power management, module loader, IOMMU and firmware services. BAV lacks complete kernel event sources, pre-operation journaling, process termination/isolation and hardware memory isolation.

## Security and release rules

- Package archives are not executed during installation.
- Archive paths are validated; current package/initramfs tools reject links and device nodes.
- A digest in an unsigned package checks byte integrity, not publisher identity.
- A Wine prefix separates application configuration but does not restrict host filesystem access.
- Browser-preview settings do not grant or revoke native process permissions.
- The boot-test image is not an installer and must not be written to a physical disk as one.

The kernel requires the remaining memory, interrupt, scheduler, process/syscall, VFS, device/driver, graphics and session layers before DAK can be described as a daily-use operating system.
