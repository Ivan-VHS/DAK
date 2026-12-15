# NEXT-10 — DAK processor portability

**Task:** Introduce a verifiable multi-ISA architecture for DAK without misrepresenting planned ports as implemented.  
**Branch:** feature/processor-portability-foundation  
**Baseline:** main at 22b4aed5569892f94d8127fdfcec6f6970e7fb00.

## Known / Inferred / Unknown

**Known**
- ARCHITECTURE.md explicitly calls DAK an experimental x86-64 foundation.
- kernel/arch/ contains only x86_64/.
- boot/build-iso.sh rejects non-x86_64 compiler targets and uses x86-specific flags, sources and ELF checks.
- kernel/linker.ld declares an x86-64 ELF output architecture.
- Root CMake only exposes ISO targets when the build host processor is x86-64; IDT/GDT tests include x86-specific headers.
- kernel/arch/x86_64/cpu.h currently exposes a 32-bit CPU feature mask.

**Inferred**
- The current Stage-1 image path cannot be reused unchanged for AArch64, RISC-V, LoongArch, PowerPC, s390x or E2K.
- Generic paging, interrupt, context, timer and CPU-topology contracts must be separated from per-ISA implementations.
- QEMU provides system-emulation coverage for several mainstream ISAs, while E2K needs vendor-toolchain/hardware evidence unless an emulator is independently verified.

**Unknown**
- Minimum supported CPU revisions and firmware profiles for each future port.
- Which target toolchains and physical boards are available in CI.
- Whether DABI64 code generation and the ELF loader isolate every x86-specific calling-convention or relocation assumption.

## Ten-stage rolling horizon

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inventory x86-only assumptions across boot, linker, MMU, interrupts, scheduler, ABI and CMake | Repository paths and code inspected | More assumptions may surface in submodules; extend inventory when code search is available | High | Verified |
| 2 | Define ISA/platform support matrix and port acceptance gate | Stage 1; reviewed portability contract and machine-readable matrix | Avoid claiming support based on compiler targets alone | High | In progress |
| 3 | Add common CPU descriptor, stable namespaced feature IDs and caller-sized bitmap | C11 API, CMake target and regression test cover large feature IDs and sparse 64-bit topology IDs | Keep feature storage caller-owned for freestanding use | High | Implemented; CI pending |
| 4 | Adapt x86-64 CPU probe to populate common descriptor and boot report | Adapter maps CPUID data; Stage-1 links it and prints vendor/model, widths, APIC ID and selected SIMD capabilities; host CPUID test is wired into CTest | CPUID and BIOS/UEFI boot jobs still require CI confirmation | High | Implemented; CI pending |
| 5 | Define HAL contracts for MMU, interrupts, timers, atomics, context and SMP | Stage 3; no architecture-specific register layouts leak into core headers | Avoid an oversized generic ops table; split by subsystem boundary | Medium | Predicted |
| 6 | Split CMake, toolchain, linker and boot profiles per target | Stages 4–5; x86-64 build remains unchanged and target selection is explicit | Boot protocols and firmware differ; use separate platform profiles | Medium | Predicted |
| 7 | Bring up AArch64 | Stages 5–6; cross-build and named QEMU virt boot; MMU/GIC/timer/PSCI/SMP evidence | QEMU board coverage does not equal real-board coverage | Medium | Predicted |
| 8 | Bring up RISC-V 64 | Shared HAL and build profiles; supervisor/SBI/Sv39-or-Sv48 boot and SMP tests | Optional extensions and platform interrupt controllers vary | Medium | Predicted |
| 9 | Bring up LoongArch64, ppc64le, s390x and E2K on separate evidence tracks | Per-target toolchains and platform specifications; each port passes its gate | E2K toolchain/hardware may be unavailable; mark blocked rather than simulated | Low | Predicted |
| 10 | Add multi-ISA CI, hardware evidence and release support declarations | Stages 6–9; matrix artifacts, QEMU logs, hardware records and conformance tests | Keep unavailable hardware jobs explicit and non-green for release certification | Medium | Predicted |

## Change log

- Reconnaissance confirmed x86-64 is the only existing kernel architecture directory and the boot image script is explicitly x86-64-specific.
- Added the common CPU metadata/feature contract, stable feature IDs and host-testable C11 regression test, wired into CMake/CTest.
- Added an x86-64 adapter that preserves the legacy CPUID API while populating the common descriptor; its host test is wired into CTest. The freestanding Stage-1 build now links the common CPU model and HAL validator and prints the detected CPU profile. CI is still pending.
- Added versioned shared HAL operation groups for CPU control, page translation, interrupts, timers and SMP, including capability validation and mock regression tests.
- Made the generic physical frame allocator's page granule an instance parameter; the old initializer remains a 4 KiB compatibility wrapper. Added 16 KiB and 64 KiB allocation/free regression coverage and removed its libc `memmove` dependency for freestanding cross-compilation.
- Extended the Clang cross-build workflow to compile the generic frame allocator alongside the CPU/HAL contracts across 11 target triples. This is compile-only coverage; page-table and kernel boot ports remain architecture-specific.
- New ISA ports remain planned until they pass boot and runtime gates.
