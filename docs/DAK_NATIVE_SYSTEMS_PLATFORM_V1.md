# DAK native systems platform v1

**Status:** native C11 foundation modules, host-testable contracts and a CPU compositor target.  
**Scope:** executable image structure, IPv4 transport primitives, PCI snapshot parsing, trusted driver lifecycle, GPU resource/queue mediation and hypervisor lifecycle mediation.

This increment adds concrete source and regression tests. It does **not** claim a production-ready GPU vendor stack, a complete network operating system, a VMX/SVM hypervisor or executable compatibility with Windows/macOS. Hardware effects remain behind trusted, target-specific backends.

## Build targets and tests

| CMake target | Source ownership | CTest |
|---|---|---|
| `dak_systems_platform` | `native/abi/executable_image.c`, `kernel/net`, `kernel/drivers`, `kernel/gpu`, `kernel/virt` | `dak-systems-platform-native` |
| `dak_framebuffer_compositor` | `kernel/graphics/framebuffer_compositor.c` | `dak-framebuffer-compositor-fallback` |

The tests construct synthetic images, network frames, PCI configuration snapshots and explicit fake backends. A fake backend verifies the contract boundary; it is not presented as a hardware driver.

## Executable formats: structural inspection only

The native inspector is exposed by `native/abi/include/dak/executable_image.h`.

| Format | Supported profile | Validation |
|---|---|---|
| ELF64 | little-endian x86-64 and AArch64 | Header/program-header bounds, PT_LOAD ranges, alignment, entry-point mapping, virtual-range overlap and W^X |
| PE32+ | AMD64 and ARM64 | MZ/PE headers, optional header, section table, raw/virtual ranges, alignment, executable entry point and W^X |
| Mach-O64 | x86-64 and arm64 thin images | Load-command bounds, segment ranges, LC_MAIN entry mapping, overlap and W^X |
| FAT Mach-O | Universal container with supported thin 64-bit slices | Architecture table, slice bounds/alignment, overlap and per-slice validation |

The inspector does not map pages or execute code. It does not resolve PE imports, apply PE/ELF/Mach-O relocations, interpret dyld export tries, verify Authenticode or Apple code signatures, validate notarization, load DLL/SO/dylib dependencies, or create a process. ELF ET_REL, ELF32, PE32, big-endian formats, Mach-O 32-bit and unknown architectures are rejected as unsupported.

An image that passes structural inspection is **not trusted**. It still requires a signature/hash policy, ABI compatibility check, dependency resolution, page-permission plan and a process loader.

## IPv4 network core and UDP socket table

The native packet layer is exposed by `kernel/net/netstack.h`.

Implemented and tested:
- Ethernet II and one 802.1Q/802.1ad VLAN tag;
- IPv4 header length/total-length validation, header checksum and explicit rejection of fragmented datagrams;
- UDP length and optional IPv4 checksum validation;
- TCP header-size and pseudo-header checksum validation;
- ICMPv4 checksum validation;
- bounded IPv4 static route table with longest-prefix and metric selection;
- fixed-capacity UDP sockets with explicit bind, send callback, bounded receive queues, stale-handle protection and dropped-datagram accounting.

The UDP socket API is in `kernel/net/udp_sockets.h`. The transmit callback is supplied by a trusted network-interface backend. No packet is sent to a physical adapter by this module alone.

Not yet implemented: IPv6, neighbour discovery/ARP resolution, DHCP, DNS, TCP connection state/retransmission/congestion control, raw sockets, multicast membership, IP fragmentation/reassembly, firewall/NAT, TLS/IPsec, network namespaces, physical NIC DMA rings, interrupt moderation or a complete POSIX/BSD socket ABI. The presence of a TCP header parser is not a TCP implementation.

## PCI and device-driver boundary

`kernel/drivers/pci_config.h` parses a complete 256-byte PCI configuration snapshot. It extracts vendor/device/class information, type-0/type-1 header metadata, I/O and memory BAR descriptors including 64-bit BARs, subsystem IDs and a bounded PCI capability list. Invalid offsets, unsupported header types and capability loops are rejected.

The parser does not read PCI configuration space, enable bus mastering, resize BARs, map MMIO, perform port I/O, allocate DMA or configure interrupts. A trusted platform enumerator must supply each snapshot.

`kernel/drivers/driver_registry.h` provides a fixed-capacity registry for statically linked drivers. Device publication is generation-aware; driver matching uses bus/vendor/device/class/capability metadata; probe/start/stop transitions are explicit. Arbitrary DLL/SO loading is intentionally absent. A registered driver is trusted kernel code and must enforce its own MMIO, DMA, IRQ, power and device-reset invariants.

No physical NIC, NVMe, USB, audio, display, keyboard, touch, Bluetooth or Wi-Fi driver is included by this increment. The generic registry is not a substitute for those vendor/device implementations.

## GPU resource and command mediation

`kernel/gpu/gpu_core.h` defines:
- generation-checked buffer handles and fixed resource slots;
- explicit READ/WRITE/VERTEX/INDEX/UNIFORM/STORAGE/COPY usage flags;
- a bounded CLEAR/COPY/BARRIER command set;
- backend-owned monotonically increasing fence sequences;
- command range/usage validation before submission;
- refusal to release a buffer until its last-use fence completes.

Only a trusted, statically linked backend may receive validated commands. Backend callbacks are the boundary at which device-specific work may begin.

No Intel/AMD/NVIDIA/Qualcomm vendor driver, DRM/KMS integration, firmware loader, GPU MMIO register sequence, DMA/IOMMU mapping, shader compiler, Vulkan/DirectX/OpenGL/Metal implementation, swapchain, presentation fence, compute shader dispatch or video decoder is shipped here. The current renderer remains the deterministic CPU framebuffer compositor. GPU acceleration is not advertised as available without a qualified backend.

## Hypervisor policy and lifecycle

`kernel/virt/hypervisor.h` supplies:
- host-feature requirements for Intel VMX/EPT or AMD SVM/NPT;
- bounded vCPU and guest-memory configuration validation;
- explicit IOMMU/interrupt-remapping requirements for future device assignment;
- generation-tagged VM state and a backend lifecycle interface for create, vCPU run, stop and destroy.

The VM object must be initialized with `dak_hv_vm_init`. A backend is required and must be trusted.

This is lifecycle mediation, not a hypervisor implementation. No VMXON/VMLAUNCH/VMRESUME path, VMCB/VMCS management, EPT/NPT page-table walker, VM exit handler, guest interrupt injection, vCPU scheduler, emulated chipset, virtio device model, snapshot/restore, migration or device passthrough is implemented. No guest code is run by the host-test backend.

## Graphics compositor

The existing `kernel/graphics/framebuffer_compositor.c` is now a first-class CMake library with CTest coverage. It provides the CPU fallback for a validated 32-bpp scanout target, clipped surfaces, alpha blending and deterministic Z ordering.

The compositor still needs kernel-owned page pinning, per-client surface capabilities, damage regions, double/triple buffering, vblank scheduling, display hotplug, input routing, color management, multi-monitor/DPI handling and a separately qualified GPU presentation backend. The kernel compositor is not yet a complete Wayland-compatible desktop compositor.

## Hardware and integration invariants

1. Unknown devices and unknown formats fail closed.
2. Every resource handle is generation-aware; every externally supplied range is bounded before use.
3. W+X executable regions are rejected by the structural inspector.
4. PCI inventory is read-only; no BAR probing or config writes are performed.
5. DMA, MMIO, port I/O, firmware writes and device resets require an explicit target-specific backend and capability.
6. A policy descriptor, parsed packet, GPU command or VM configuration does not itself grant operating-system authority.
7. Host fake backends are test fixtures, not physical-hardware evidence.

## Remaining platform work

The next implementation gates are: real ACPI/PCI enumeration; IOMMU-backed DMA mapping; actual PCI/virtio NIC drivers; full IPv6 and TCP; signed driver package loading; per-device display backends; GPU buffer mapping and synchronization; shader/compiler/API adapters; a tested VMX/SVM entry/exit path; and a kernel executable loader integrated with process address spaces, W^X page tables and DABI64.

BIOS/UEFI boot qualification, QEMU device tests and physical hardware tests must be recorded independently. Passing host CTest does not prove that a subsystem works on a real device.
