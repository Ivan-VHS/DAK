# DAK native platform

The native tree is an early x86-64 bring-up track. It runs alongside Mora, host user-space services and the C++ Windows compatibility utility.

## Build targets

From the repository root:

```sh
make -C native kernel initramfs test services-test
make -C native compat-test
```

The kernel needs Clang/LLD. The Windows compatibility tool needs CMake 3.20+ and a C++20 compiler. The Wine runner requires a POSIX host and a separately installed Wine build. The Wayland compositor requires wlroots 0.19 and Wayland development headers. ISO staging additionally requires the Limine BIOS/UEFI assets and xorriso.

## Current status

| Subsystem | State | Boundary |
|---|---|---|
| Kernel | Early bring-up with security foundation | Freestanding x86-64 ELF, Limine base revision 6 requests, COM1 logging, memory-map summary, framebuffer test pattern and linked C11 BAV event/risk/authorization core initialized at boot; no live event hooks or enforcement |
| Bootloader | Integrated external project | Limine config and ISO staging; Limine itself is not forked or modified |
| initramfs | Builder implemented | Deterministic newc CPIO generator and an early init script; kernel does not yet unpack it or launch PID 1 |
| Wayland compositor | Preview bring-up | wlroots backend, renderer, output frame path, compositor and xdg-shell globals; input seat/focus and desktop policy remain unfinished |
| Package manager | Local prototype | SHA-256 verified, traversal-safe, staged package store with list/verify/remove |
| Driver ABI | Contract only | Versioned C header; security admission policy exists in Reaper branch, but no kernel module loader or device model exists yet |
| GPU acceleration | Host integration only | wlroots/Mesa EGL-GLES renderer path; no GPU driver or DRM subsystem in the DuckOS kernel |
| AI sandbox | Linux host wrapper | Bubblewrap namespaces, network isolation, reduced filesystem view and resource limits; not a kernel security boundary |
| Installer image | Builder integrated | Hybrid BIOS/UEFI ISO staging; it currently boots the bring-up kernel, not a complete desktop installation |

## Compatibility CLI

The current kernel is intentionally small. It validates the Limine base revision, initializes a serial console and the fixed-capacity C11 security event/risk engine, reports bootloader information, the HHDM offset, usable RAM and boot modules, and paints the provided 32-bit RGB framebuffer. It then halts safely. The security API is linked into the freestanding kernel image and initialized, but there are no process/filesystem/network/driver callbacks to submit live events and no privileged enforcement broker yet.

Not implemented: GDT/IDT ownership, APIC and interrupt routing, physical/virtual page allocators, SMP startup, scheduler, syscall boundary, process loader, VFS, filesystem drivers, PCI enumeration, USB, storage, networking, power management, module loader, IOMMU and firmware services. The BAV core does not yet have kernel event sources, filesystem pre-operation journaling, process termination/isolation, hardware memory isolation or driver quarantine. These are explicit future milestones, not hidden behind placeholder APIs.

## AI compute primitives

The host-side `dak_neuro_runtime` library provides bounded F32 matrix multiplication,
stable row-wise softmax, layer normalization, single-query scaled dot-product attention,
valid 1D convolution and max pooling. It is built and tested with the root CMake/CTest
targets. Reaper's `stdlib/ai_primitives.rpr` source is mirrored at
`native/reaper/stdlib/ai_primitives.rpr`.

This library is not linked into the freestanding kernel and does not imply an NPU,
GPU, DMA, ONNX loader, model scheduler or syscall service. See
`docs/DAK_NEURO_RUNTIME_V1.md` for ABI, limits and the complete boundary.

## Security and release rules

- No package archive is executed during installation.
- Archive paths are validated; links and device nodes are rejected by the current package/initramfs tools.
- A digest in an unsigned package checks integrity, not publisher identity.
- The Wine prefix separates app configuration but does not restrict host filesystem access.
- The browser desktop's Sentinel settings do not grant or revoke native process permissions.
- The boot-test image is not an installer and must not be written to a physical disk as one.

The kernel still needs memory management, interrupt routing, a scheduler, process/syscall support, VFS, device enumeration/drivers, native graphics and a full session lifecycle before it can be called a daily-driver OS.
