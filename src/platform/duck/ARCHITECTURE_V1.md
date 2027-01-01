# Duck platform and runtime expansion

This workstream extends the existing Duck kernel and user-space architecture in one reviewable branch. It composes with the established Limine boot handoff, DABI64 contracts, Reaper-owned policy, device registry, GPU HAL/RHI, native X11 compositor and Mora desktop identity. It does not replace those components or claim universal hardware support.

## Execution and trust boundaries

- **Boot and kernel:** the current image still boots through Limine. Boot protocol validation and kernel initialization are native. A Duck-owned BIOS/UEFI bootloader and a complete firmware matrix are not delivered here.
- **Kernel mechanisms:** C11 and x86_64 assembly own privileged entry, context-switch, memory, interrupt, resource and device mechanisms. A compiled mechanism is not automatically enabled in a running image.
- **Reaper:** Reaper owns deterministic process, scheduling, memory and service policies. Its new platform admission calls are policy decisions; they do not execute privileged instructions.
- **Components:** the new C registry accepts a versioned manifest, requires an injected signature verifier, checks granted capabilities and controls lifecycle callbacks. Rust supplies a no_std validator for the C-compatible manifest; C++ supplies a typed host wrapper. This is a static/in-process component host, not an isolated microkernel loader.
- **Services and applications:** user-space services remain behind the DABI64 and capability/service contracts. Mora is the single desktop/session centre.
- **Graphics and AI:** the graphics layer remains a generic backend contract and fault recovery policy. The AI addition is a CPU float32 dense inference runtime; neither one implies a production GPU driver or GPU inference path.

## Platform substrate

### ACPI, PCI and resource ownership

duck_acpi_find_rsdp scans a caller-selected physical window at the ACPI alignment and validates both RSDP checksums. duck_acpi_read_mcfg follows a validated RSDT/XSDT root and copies the MCFG table through an explicit physical-read provider. Checksums are streamed through a small fixed buffer so early-boot code does not reserve a megabyte-sized stack array.

duck_pci_ecam_parse_mcfg validates MCFG allocation records and rejects overlapping windows. duck_pci_ecam_bind binds a mapping established by the caller; duck_pci_ecam_read32 reads standard and extended PCIe config offsets. It does **not** discover ACPI root tables itself or map physical MMIO. The caller must establish a correctly sized mapping with device/uncached attributes and protect it against concurrent config transactions.

duck_pci_resource_manager tracks bounded IO/MMIO windows and owner-tagged resource leases. It does not yet size PCI BARs, assign firmware resources, allocate bridge windows or perform hot-plug resource rebalancing.

### DMA and IOMMU

duck_dma_domain validates aligned ranges, tracks bounded mappings, exposes explicit sync-for-device/sync-for-CPU callbacks and fails closed when policy requires an IOMMU but no map/unmap provider exists. Identity DMA is only available when the caller explicitly configures a safe aperture with IOMMU not required. A real IOMMU implementation, cache maintenance provider and device-specific DMA masks are separate qualification gates.

### CPU, APIC and scheduling

duck_cpu_probe reads CPUID into a fixed-size capability record. A CPUID bit is only a hardware report; it is not permission to enable AVX state, APIC, paging modes or MSRs.

duck_apic exposes a bounded callback-backed Local APIC register contract for EOI, timer programming and IPI submission. It expects an already mapped APIC provider. It does not discover MADT, enable APIC mode, install interrupt vectors or start application processors.

duck_scheduler contains fixed-capacity per-CPU ready selection, priorities, affinity, tick accounting, time-slice expiry and high-priority reschedule requests. duck_sched_context_init creates the initial x86_64 stack frame, and duck_x86_64_context_switch saves/restores SysV callee-saved registers. These pieces are not yet connected to the boot timer, APIC IPI path or AP startup. The scheduler lock API must be called with local interrupts masked by its kernel caller to avoid same-CPU interrupt re-entrancy.

### Syscall entry

The syscall runtime includes a bounded syscall table, capability checks, user RIP/RSP and selected RFLAGS validation, an injectable MSR programming provider, and an x86_64 SYSCALL/SYSRETQ entry assembly path. The per-CPU ABI uses GS offsets 0/8/16 for kernel stack, saved user stack and syscall context.

Before the assembly entry can be enabled, each CPU must have a valid kernel GS base, aligned kernel stack, GDT selector layout, TSS/IST and an established Ring-3 process context. The current boot path does not configure those pieces or activate Ring 3. Do not call the assembly stub until that initialization is complete.

## Storage and I/O controller primitives

### VFS

duck_vfs is a fixed-capacity in-memory filesystem namespace with canonical absolute-path validation, directories, regular files, handles, seek/read/write/stat/readdir/unlink and capability-based read/write admission. Handle and node slots are reusable. File payloads use a fixed storage arena which is not reclaimed after unlink. The VFS is volatile; it is not yet connected to a block layer, persistent filesystem, journaling or crash recovery.

### xHCI and NVMe

duck_xhci provides fixed-size TRB formats and producer/event ring primitives, including cycle-bit and Link-TRB handling. duck_nvme provides submission/completion queue data structures, command IDs and bounded PRP construction. These are controller-runtime building blocks, not live device drivers.

No xHCI controller run-state, USB enumeration/class stack, USB mass storage, NVMe admin queue/identify/controller initialization, real doorbell/MMIO provider or end-to-end DMA/interrupt integration is enabled in the current boot path. SATA/AHCI and NIC vendor drivers remain future work.

## GPU and Mora

The existing native/graphics targets provide a generic GPU resource/command contract and bounded fault recovery callbacks. The existing native/mora-x11.c target is an X11 compositor/window-manager backend. The new native/mora_native C++ target provides a tested session/window/workspace model. These are separate layers; they are not yet one boot-launched native GPU-accelerated Mora session.

There are no production AMDGPU, Intel Xe/i915 or NVIDIA kernel drivers in this change. Their firmware, command submission, memory management, interrupts, reset and DRM/KMS support require vendor-specific implementations and hardware qualification. A generic backend interface must never be described as one of those drivers.

### Service Yard

`duck_service_yard` is a bounded user-space/host service lifecycle runtime. It registers services with dependency IDs and capability requirements, enforces start ordering, prevents stopping a service while dependents are running, performs health checks, applies restart limits and shuts services down in reverse registration order. Lifecycle callbacks run outside the registry lock; state transitions are committed under the lock.

This is not process creation, a kernel daemon loader, or a sandbox. Service callbacks execute in the host process and must obey their own thread-safety and failure contracts. A future DABI64 Service Manager adapter can use this runtime while Reaper remains the policy owner.

## Rust/C++ components and AI

The C component registry has a versioned ABI, fixed capacity, an injected signature-verifier callback, capability checks and start/stop/unregister transitions. The optional Rust no_std crate validates the language-neutral manifest. The C++ host wrapper calls the same lifecycle API. This does not load arbitrary ELF/PE plugins, provide memory isolation or make Rust code safe to call without a verified ABI.

The CPU AI runtime validates bounded float32 tensor shapes and runs dense layers with linear, ReLU and numerically stable softmax activation. It does not yet parse model files, tokenize input, execute transformer attention, run quantized kernels, use GPU acceleration or support a broad model format.

## Build and verification

The root CMake graph registers separate targets for platform hardware, kernel runtime, I/O controller primitives, VFS, Service Yard, component runtime, CPU inference and the native Mora session. The freestanding kernel Makefile includes the corresponding C and x86_64 assembly source files. Tests are registered separately for the host contracts.

A successful compilation or host contract test proves only the behavior exercised by that test. The full root build, boot image, QEMU matrix, Ring-3 transition, SMP stress, controller initialization, vendor graphics, persistent storage, native Mora rendering and physical-hardware qualification must be tracked as separate release gates.

## Maturity vocabulary

implemented means a bounded source implementation and its contract exist. partial means some mechanism is present but the full runtime/integration gate is incomplete. specified means only the boundary and acceptance criteria are defined. not_started means no owned implementation exists. The current per-layer status and evidence paths are in platform_manifest.v1.json.
