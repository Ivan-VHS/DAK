# DAK Processor and ISA Portability

**Status:** Architecture contract and staged implementation plan  
**Scope:** DAK kernel, boot path, DABI64, scheduler, native drivers and build/test pipeline.

## Goal

DAK must be portable across processor **architectures**, not tied to one CPU vendor or one desktop model. The kernel remains one product with one architecture-neutral core and independently maintained architecture/platform ports.

There is no honest way to promise one binary for every processor. Instruction sets, privilege models, interrupt controllers, MMUs, firmware interfaces and boot protocols differ. The deliverable is a reproducible DAK build and boot port for each declared target, with runtime feature detection inside each port.

A CPU model or brand is not an ISA. Intel and AMD processors share the x86-64 ISA family; ARM vendors build AArch64 SoCs; RISC-V implementations expose different optional extensions. DAK selects code by ISA and verified capabilities, not by marketing name.

## Target matrix

The machine-readable inventory is in the repository's .architecture/processor-support.v1.json file. These are target families, not claims that all listed ports already boot.

| Priority | Target family | CPU coverage examples | Current repository evidence | Planned proof |
|---|---|---|---|---|
| P0 | x86-64 | Intel, AMD, compatible hypervisors | Existing experimental x86-64 boot, paging, interrupt and CPU files | Keep the current stage-1 path green; add generic CPU discovery and SMP tests |
| P1 | AArch64 | ARM Neoverse/Cortex, Apple Silicon, Ampere, Qualcomm and other ARMv8-A systems | No AArch64 kernel port found in the current tree | Cross-build, QEMU virt boot, MMU, GIC/timer, PSCI/SMP and real-board validation |
| P1 | RISC-V 64 | RV64 implementations with supervisor mode and an MMU | No RISC-V kernel port found in the current tree | Cross-build, QEMU virt boot, SBI, Sv39/Sv48, PLIC/APLIC/IMSIC as applicable, timer and SMP |
| P1 | LoongArch 64 | LA64 processors | No LoongArch kernel port found in the current tree | Cross-build, QEMU LoongArch machine boot, CSR/MMU/interrupt/timer and SMP |
| P1 | PowerPC 64 | Power ISA, initially little-endian ppc64le | No PowerPC kernel port found in the current tree | Cross-build and QEMU pseries/powernv profile, MMU, interrupt controller and SMP |
| P1 | s390x | IBM Z-compatible systems | No s390x kernel port found in the current tree | Cross-build and QEMU system boot; validate big-endian contracts, DAT and interrupt model |
| P1-special | E2K | Elbrus / MCST processors | No E2K port or toolchain evidence found in the current tree | Vendor toolchain, ABI/ELF conformance and physical-hardware validation; do not claim QEMU coverage without evidence |
| P2 | 32-bit and legacy families | i686, ARMv7-A, RV32, MIPS32/64, SPARC and other viable MMU systems | Not currently established as boot targets | Separate target profiles and ABI decisions; no silent downgrade from DABI64 |

GPU, NPU, DSP and other accelerators are devices behind a driver/compute interface. They are not interchangeable with a CPU boot architecture and do not receive a kernel ISA port through this matrix.

## Required architecture split

Keep the following layers distinct:

1. **Kernel core:** scheduler policy, process model, virtual-memory policy, VFS, IPC, capabilities, security and generic resource accounting. No inline ISA instructions, register names, fixed page-table layouts or vendor CPUID logic.
2. **Architecture HAL:** CPU entry and early setup, exception/context frames, interrupt masking and dispatch, atomics, barriers, TLB invalidation/shootdown, cache maintenance, per-CPU state, timer primitives and context switching.
3. **Platform layer:** firmware handoff, ACPI or Device Tree, interrupt-controller discovery, timers, PCI/PCIe and platform devices. A CPU ISA may run on many materially different boards and SoCs.
4. **Device Fabric:** bus enumeration and drivers behind versioned contracts; drivers must not assume one CPU family.
5. **ABI and executable loader:** stable DAK process/syscall semantics with architecture-specific ELF machine IDs, relocations, calling conventions and entry trampolines.
6. **Build and evidence:** one explicit toolchain, linker script, boot protocol, image type and test profile per architecture/platform pair.

Suggested source layout:

    kernel/arch/common/       ISA-neutral CPU, feature and HAL contracts
    kernel/arch/x86_64/       x86-64 implementation
    kernel/arch/aarch64/      AArch64 implementation
    kernel/arch/riscv64/      RISC-V 64 implementation
    kernel/arch/loongarch64/  LoongArch 64 implementation
    kernel/arch/powerpc64/    PowerPC 64 implementation
    kernel/arch/s390x/        s390x implementation
    kernel/arch/e2k/          E2K implementation
    kernel/platform/<name>/   Board, firmware and interrupt-controller choices

A directory or descriptor is not a supported port. Do not add empty architecture stubs and call them support.

The existing `foundation/page_table.c` and `page_table.h` are specifically a four-level, 48-bit-canonical x86-64 PML4 implementation despite their historical `foundation/` location. They are not the generic MMU. New architecture ports must implement their own page-table mechanics behind the HAL memory operations; the x86 page-table code stays confined to the x86-64 profile during the build-layout split.

## Implemented shared contracts

The current portability foundation has two freestanding C11 contracts:

- `kernel/arch/common/cpu_model.h` / `cpu_model.c`: stable ISA identifiers, explicit register and address widths, byte order, 64-bit sparse topology IDs and a caller-sized CPU feature bitmap. Feature identifiers are namespaced by ISA; storage is supplied by the caller.
- `kernel/arch/common/arch_hal.h` / `arch_hal.c`: versioned capability groups for CPU control, memory translation, interrupts, timers and SMP. The validator rejects incomplete groups—for example, SMP without interrupt IPIs or TLB shootdown—and validates the target's page-size catalogue.

The x86-64 CPUID adapter now populates the shared CPU descriptor while retaining the legacy probe interface. The Stage-1 boot image links the common CPU model, HAL validator and x86 adapter; early boot reports the detected vendor/model, register and address widths, logical CPU identifier and selected SIMD capabilities. Host tests are registered in CMake/CTest. These contracts establish the seam for future ports; they do not yet provide AArch64, RISC-V, LoongArch, PowerPC, s390x or E2K boot implementations.

## CPU inventory and feature discovery

- Enumerate logical processors from firmware/platform topology and architecture-specific discovery. IDs are sparse hardware identifiers, not array offsets.
- Preserve package, die, cluster, core and thread identity with 64-bit fields. Do not infer physical-core count from logical-processor count.
- Record each logical CPU independently. Hybrid CPUs and heterogeneous SoCs must not be flattened into one false global feature set.
- Use caller-sized feature bitmaps / extensible feature catalogues. Do not use one 32-bit mask as the long-term cross-ISA feature contract or bake in a four-feature ceiling.
- Record architectural widths explicitly: general-register width, physical-address width, virtual-address width and byte order. Never infer physical-address width from pointer width.
- Discover optional vector, crypto, virtualization, cache, atomic and security extensions at runtime. A feature is usable only after its required architectural state and OS enablement are active.
- Compile the baseline kernel for the documented minimum ISA. Do not use -march=native or assume AVX, AVX-512, NEON, SVE, RVV or another optional extension in common code.
- Dispatch optimized routines per CPU capability and ensure thread migration cannot execute code unsupported by the destination CPU. Use capability-compatible scheduling groups or pinning where necessary.

The first shared CPU descriptor and caller-sized feature bitmap live in kernel/arch/common/cpu_model.h and cpu_model.c. Architecture backends must populate that contract; it does not by itself establish a new boot port.

## Width, memory and paging policy

- Use uintptr_t for in-process pointers and size_t for object sizes; use explicit physical/virtual address types for kernel address domains.
- Physical addresses, CPU identifiers, topology IDs, counters and resource quantities use widths that can represent the target and are range-checked before arithmetic.
- Treat page size, page-table depth, leaf sizes, address canonicality, access bits, execute-disable behavior, cacheability and TLB maintenance as architecture properties. The physical frame allocator accepts an explicit power-of-two page granule per allocator instance; its legacy initializer retains the x86-64 4 KiB default, while architecture ports can select their own granule.
- Support all page granules actually offered by a declared port (including 4 KiB, 16 KiB or 64 KiB where applicable); do not encode 4 KiB or x86-64 PML4 assumptions in generic VM code.
- Do not hard-code an x86 physical-address mask, the x86 CR3 format, a fixed 48-bit virtual address, or a single memory-map ceiling in common code.
- Keep DMA addresses distinct from CPU physical addresses. Add IOMMU and cache-coherency rules to the platform/device contracts.

## Interrupts, time and SMP

Each port must provide documented semantics for interrupt priority/masking, exception frames, interrupt-controller EOI, local timers, monotonic time, inter-processor interrupts, CPU start/stop, barriers, atomic operations and TLB shootdown. Generic scheduler code sees stable operations and normalized events—not raw APIC, GIC, PLIC, IMSIC, LoongArch IOCSR or E2K register layouts.

SMP must be validated with sparse CPU IDs, unequal core counts, SMT, multiple clusters, CPU hotplug where supported, and mixed feature profiles. Timer frequency and counter width are runtime properties.

## DABI64 and executable compatibility

DABI64 remains the common 64-bit application/system-call contract. It must not encode x86-64 registers or x86 calling-convention assumptions into public structs. Each port supplies its native calling convention, syscall entry/return path, exception-to-signal mapping, ELF64 e_machine, relocation set, TLS model and user-entry frame.

The loader must reject binaries for another machine type before mapping executable segments. If a target needs a different data model or byte order, make that an explicit ABI profile and conformance suite; do not reinterpret a foreign binary as native code.

## Firmware and boot

Treat boot protocol and platform as separate from ISA. A port must identify its supported handoff protocols, firmware services, memory map, framebuffer/console path and device discovery source. ACPI and Device Tree are inputs to platform discovery, not architecture-independent truths about every board.

The current boot/build-iso.sh, boot/entry.S, kernel/linker.ld and kernel/arch/x86_64/ files form an x86-specific path. Split the build into per-target toolchain, linker, entry, platform and image profiles without weakening the current x86 validation.

## Build and release contract

For every architecture/platform pair, the release record must include:

- compiler and linker versions, target triple and minimum ISA flags;
- firmware/boot protocol and emulated or physical machine profile;
- ELF class, endianness, machine ID, program headers and relocation validation;
- image hash and reproducible build inputs;
- QEMU system boot where supported, serial log, kernel self-test and panic-path test;
- memory-map, page-table, interrupt, timer and SMP conformance;
- user-mode entry, syscall ABI and one user-space service;
- a hardware validation record for at least one real device before production support.

The CI compile-only matrix also checks i386, ARMv7-A, RV32 and MIPS32 common contracts; this does not promote them to DAK kernel targets or native DABI64 support. The workflow `.github/workflows/processor-portability.yml` compiles the freestanding C11 CPU model, HAL validator and physical frame allocator for x86-64, AArch64, RV64, LoongArch64, PowerPC64 in both byte orders, s390x, i386, ARMv7-A, RV32 and MIPS32. E2K remains on a vendor-toolchain track. This is compile-only evidence, not a kernel boot or release-support declaration. Cross-compilation is a build result, not a boot result. A QEMU boot is evidence only for its named QEMU machine/profile. Physical hardware, firmware and driver coverage must be reported separately.

## Rollout order

1. Preserve the x86-64 stage-1 baseline and extract generic CPU metadata/feature contracts.
2. Split architecture HAL from platform firmware and device discovery.
3. Add AArch64 boot, MMU, interrupts, timer, context switching and SMP.
4. Add RISC-V 64 using an explicit supervisor/SBI/MMU platform profile.
5. Add LoongArch 64 and its distinct CSR/ELF/interrupt semantics.
6. Add PowerPC 64 and s390x as separate endian/platform tracks.
7. Add E2K with vendor toolchain and hardware evidence.
8. Add viable 32-bit/legacy ports only with explicit ABI and memory-model contracts.
9. Build a multi-architecture CI matrix with cross-build, QEMU and hardware evidence labels.
10. Declare support only after the complete acceptance gates above pass.

## Acceptance gate for a supported processor target

A target is **supported** only when the DAK team can reproducibly build its image, boot it on a named emulator or physical machine, initialize memory management and interrupts, enumerate all expected CPUs, run the scheduler on multiple CPUs where available, start a user process through the declared ABI, run a service, and recover/report a deliberate test fault. A CPU feature detector or successful compiler invocation is not sufficient.

## References

- [QEMU system emulation targets](https://www.qemu.org/docs/master/about/emulation.html) — architecture coverage for repeatable machine-level tests.
- [QEMU system emulation overview](https://www.qemu.org/docs/master/system/introduction.html) — machine types and architecture-specific behavior.
- [Linux kernel LLVM build support](https://docs.kernel.org/kbuild/llvm.html) — cross-architecture compiler coverage is not proof of kernel support.
- [Linux kernel page-table differences](https://docs.kernel.org/mm/kernel-page-tables.html) — paging behavior and APIs differ by architecture.
- [LoongArch ELF ABI](https://loongson.github.io/LoongArch-Documentation/LoongArch-ELF-ABI-EN.html) — target-specific register and ELF conventions.
