# Native hardware frameworks v1

**Contract:** \`pytyliki.native-hardware-frameworks.v1\`  
**Status:** partial — C11 bootstrap/reference implementation and fake-backend tests  
**Branch:** \`feat/native-frameworks-20-v1\`

## Purpose

This module gives Pytyliki one shared, bounded contract surface for low-level system design. The twenty public framework names remain independently discoverable, while common address, target, ownership, capability, ABI and verification rules are implemented once.

The work builds on the existing \`low_level_contract\` and embedded lifecycle model. It does not turn the processor workstation into a kernel, hypervisor, bootloader, firmware programmer or driver installer.

## Framework catalogue

| # | Public framework | Domain | Contract |
|---:|---|---|---|
| 1 | **BIG NATIVE One** | Target | Versioned processor/board target identity, address width, word width, byte order, bus width, cache line, CPU count and operating envelope. |
| 2 | **GROW HYPER Single** | SMP topology | Fixed-capacity logical CPU, package, core, thread and APIC topology with duplicate and state validation. |
| 3 | **KLOP SU Unique** | Address spaces | Distinct physical, virtual, MMIO and port-I/O addresses; checked ranges and typed offsets prevent accidental address-space substitution. |
| 4 | **KLO SOP Any** | Memory layout | Explicit aggregate size, alignment, field extents and packed-layout validation. |
| 5 | **F SUPREME Some** | DMA descriptors | Validates physical DMA buffer span, capacity, direction, alignment, boundary and mapped RAM permissions. It does not allocate, map, submit or synchronize DMA. |
| 6 | **RETRY SUPRA Another** | Retry policy | Deterministic retry counts (hard limit: 64) and capped delay schedules; the caller owns waiting, cancellation and deadlines. |
| 7 | **RETURN GOD Certain** | Operation result | Versioned request/result envelope with status, request identity, requested/completed counts and explicit partial-result policy. |
| 8 | **OBSESSION BOG Specific** | CPU registers | Capability-gated CR0/CR2/CR3/CR4 and general execution-register access through a supplied target backend. |
| 9 | **PLAGUE LEVEL Individual** | MMIO | Typed device-register width, masks, permissions and side-effect declarations over the existing fenced bus abstraction. |
| 10 | **VER JUDO Particular** | IRQ/exceptions | Fixed-capacity IRQ and exception handler registry with bounded/no-block/no-allocation declarations and explicit dispatch capabilities. |
| 11 | **DER JUSTICE Sole** | Ownership | Generation-checked exclusive resource leases with explicit claim, transfer and release. |
| 12 | **DIR SERUM Individualized** | Atomics | Fixed-width C11 atomic load/store/fetch-add/compare-exchange with validated explicit memory ordering. |
| 13 | **TYP SR Singular** | ABI | Target-checked pointer representation, \`size_t\`, endianness, calling convention, stack alignment, red-zone and runtime flags. |
| 14 | **TU CONN Atypical** | CPU instructions | Target-supplied instruction/intrinsic gateway for CLI/STI/HLT/CPUID/RDTSC/INVLPG and fences, plus bounded inline-assembly operand/constraint metadata gated by a separate capability. This module validates descriptors but does not parse full compiler dialects or emit machine code. |
| 15 | **VA CONNECTIVE Distinct** | Device identity | Typed PCI, USB, ACPI and platform identity descriptors. This is not a device enumerator or driver registry. |
| 16 | **VQ ASSAULT Standalone** | Freestanding | Checks entrypoint, stack budget and declared libc/GC/exceptions/thread-runtime/hidden-allocation/TLS constraints. |
| 17 | **BOMOND BIG Exclusive** | Capabilities | Explicit grant/deny set with deny precedence, unknown-bit rejection and a generation field. No capability is granted implicitly. |
| 18 | **BAMOND TROUBLE Independent** | Per-CPU data | Fixed-capacity caller-owned per-CPU counters keyed by logical CPU identity; no implicit TLS or scheduler integration. |
| 19 | **FEL FIRE Unspecified** | Evidence | Supported/unsupported/unknown feature observations with typed provenance. Unknown is not silently converted to unsupported. |
| 20 | **SYSTEM MAKER One-of-a-kind** | System verification | Read-only composition of target, memory map, topology, ABI, capabilities, freestanding constraints and feature evidence into a failure mask. |

## Shared implementation

Public API: \`src/native_frameworks.h\`  
Implementation: \`src/native_frameworks.c\`  
Tests: \`tests/test_native_frameworks.c\`

The module uses fixed-capacity caller-owned structures. Retry policies are capped at 64 attempts; topology, layouts, traps, leases and feature observations have explicit fixed limits. It does not allocate from the heap. Range arithmetic is checked before indexing or accepting spans. Resource ownership is explicit and generation-checked. Unsupported values and states fail closed.

The existing low-level bus remains the only route used by the MMIO wrapper. It validates the target and memory map, checks access width/alignment/permissions/capabilities, calls a supplied backend and applies device fences. The framework does not provide a default physical backend.

### Important API boundaries

- **Physical and virtual memory:** addresses are represented and validated. This module does not create page tables, map physical pages, switch address spaces or implement a frame allocator.
- **CPU registers and instructions:** function calls are dispatched to a caller-supplied backend. Privileged instructions are never executed by the reference model itself.
- **MMIO:** reads/writes route through the existing backend and device fences. Side-effectful register operations require an additional capability. A backend must be target-qualified before being connected to real hardware.
- **DMA:** descriptors are validated against a declared memory map. There is no DMA allocator, IOMMU mapper, cache-maintenance implementation, queue submission or completion interrupt.
- **Interrupts/exceptions:** handler registration/dispatch is a deterministic reference contract. It does not install IDT entries, route APIC/IOAPIC interrupts or enter a real CPU trap context. Handler flags are declared constraints, not a formal proof of WCET or ISR safety.
- **Atomics:** use the C11 atomic implementation available to the bootstrap compiler. Lock-freedom is not assumed or certified for every target.
- **Linker sections:** \`pl_nf_section_validate\` validates declared section metadata and rejects invalid or W+X combinations. It does not emit object sections, resolve linker symbols or run a linker.
- **Device protocols:** PCI/USB/ACPI values are identity descriptors only. No enumeration, transport, device configuration or driver operation is performed.
- **SMP:** topology and per-CPU storage are models. CPU startup, IPI delivery, scheduling and cross-core barriers require target-specific runtime support.

## Safety model

All capabilities are opt-in. The framework's own capability catalogue starts with no grants. Register writes, privileged instructions, MMIO side effects, IRQ dispatch, exception dispatch, context capture/restore and inline-assembly translation use separate capability bits. Denials cannot be overridden by a simultaneous grant because an overlapping grant/deny set is rejected.

Keep these invariants:

1. Discovery and validation are read-only.
2. No implicit heap allocation, GC, exception unwinding, blocking wait or hidden synchronization is introduced.
3. Every address has an explicit address-space kind, extent and width.
4. MMIO is never treated as ordinary RAM; device fences and backend error states remain visible.
5. A reported post-write fence failure means the device may already have observed the write. The caller must treat completion as uncertain and apply target-specific recovery.
6. No firmware, BIOS/UEFI, microcode, voltage, clock, power-limit, driver or device configuration is changed by this module.
7. A fake backend proves the reference contract only. It is not hardware qualification.

## Example: validate a target profile

The snippet uses the existing C11 bootstrap ABI. It demonstrates metadata validation only; it does not boot a system or access hardware.

\`\`\`c
pl_nf_system_profile profile = {
    .version = PL_NF_ABI_VERSION,
    .target = &target,
    .memory_map = &memory_map,
    .topology = &topology,
    .abi = &abi,
    .capabilities = &capabilities,
    .freestanding = &freestanding,
    .features = features,
    .feature_count = feature_count
};

uint32_t failures = 0u;
pl_nf_status status =
    pl_nf_system_profile_validate(&profile, &failures);

if (status != PL_NF_OK) {
    /* Keep the failure mask; do not infer missing hardware properties. */
}
\`\`\`

For real device access, a platform integration must supply its own audited backend, exact CPU/board profile, datasheet-derived register semantics, capability grant, fault-injection tests and hardware-in-the-loop evidence. The reference module intentionally supplies none of these.

## Build and tests

The CMake core target includes \`src/native_frameworks.c\`; the public header is installed with the existing Pytyliki headers. CTest target:

\`\`\`sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
\`\`\`

Test name: \`native-hardware-frameworks-v1-tests\`.

The focused test uses a deterministic fake RAM/MMIO/CPU/trap backend. It checks the framework catalogue, capability denial, topology uniqueness, address ranges, memory layout, DMA boundaries, retry saturation, result invariants, CPU callback gates, MMIO masks/fences, trap contracts, stale ownership generations, atomic ordering, ABI constraints, linker sections, device identity, freestanding constraints, per-CPU counter bounds, tri-state evidence and complete-profile rejection.

## Pytyliki language migration gate

This branch adds a **C11 bootstrap/reference bridge**, not a new executable Pytyliki source-language implementation. The repository does not yet contain a complete Pytyliki compiler/source runtime, so naming this C file \`.ptl\` or claiming it was compiled as Pytyliki would be inaccurate.

The intended language-native successor is a Pytyliki module (planned path: \`src/pytyliki/native_frameworks.ptl\`) with the same public contract. Do not create or advertise that file as executable until the canonical Pytyliki grammar, typed IR, verifier, compiler/backend and native conformance runner exist.

C11 retirement is gated on all of the following:

- a normative Pytyliki source/IR contract for target, address spaces, regions, effects, capabilities, ownership, atomics, ABI and diagnostics;
- compiler/verifier support for bounded memory and hardware effects;
- differential conformance vectors against this reference implementation, including invalid input, overflow, capability denial, stale generation and partial completion;
- reproducible builds and cross-platform native tests;
- target-specific hardware-in-the-loop qualification before any physical MMIO/DMA/IRQ/CPU-operation claim;
- a documented compatibility window for the existing Pytyliki C ABI consumers.

The current maturity remains **partial** until the language-native implementation and target-specific evidence are delivered.
