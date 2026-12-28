# DAK Kernel Subsystems v1

DAK now has one versioned inventory for the 55 kernel/platform responsibilities in this map, plus a small allocation-free runtime registry for tracking whether each responsibility has actually started, become ready, degraded or failed.

- Machine-readable catalogue: [`.architecture/kernel-subsystems.v1.json`](../../.architecture/kernel-subsystems.v1.json)
- JSON Schema: [`.architecture/kernel-subsystems.v1.schema.json`](../../.architecture/kernel-subsystems.v1.schema.json)
- Runtime state registry: [`kernel/subsystems/registry.h`](../../kernel/subsystems/registry.h) and [`registry.c`](../../kernel/subsystems/registry.c)
- Host test: [`tests/test_kernel_subsystem_registry.c`](../../tests/test_kernel_subsystem_registry.c)
- Repository validator: [`tools/validate_kernel_subsystems.py`](../../tools/validate_kernel_subsystems.py)

## Maturity is not a completion claim

Every entry uses one of three evidence labels:

| Label | Meaning |
|---|---|
| `partial-source` | A relevant source implementation exists. The complete contract, runtime wiring and hardware qualification are not established by source presence alone. |
| `contract-only` | An adjacent interface, policy or design source exists, but a dedicated implementation was not identified. |
| `planned` | No dedicated implementation source or contract was identified in the inspected kernel tree. |

Each entry sets `runtime_integration` and `hardware_qualification` independently. Six early-boot paths now carry `stage1-bootstrap` evidence: validated firmware handoff, first-stage boot handoff, serial early console, CPU exception IDT, physical frame allocator and active x86-64 page tables. The other 49 entries remain `not_proven`. Hardware qualification remains `not_proven` for all 55. A file existing in the repository is not proof that a feature is reachable through DABI64, safe under SMP, or qualified on physical hardware.

The runtime registry state is independent from source maturity. It starts every ID in `declared`; initialization code may transition an ID through `starting` to `ready`, `degraded` or `failed`. The registry never marks a subsystem ready by itself. Bootstrap use is single-writer; after SMP is enabled, callers must provide external serialization.

## Integration boundary

The registry is a fixed 55-entry byte table. It performs no allocation, I/O, locking, logging or hardware access and is linked into the freestanding Stage 1 image. The boot entry marks the six proven bootstrap components ready only after their corresponding initialization/checkpoints succeed. Remaining entries stay `declared`; the registry is a lifecycle primitive, not an implementation of the 55 listed facilities. Invalid IDs, states and illegal lifecycle jumps are rejected. A retry path is explicit: `failed → starting`.

The root CMake graph builds the registry as a C11 static library and runs its host contract tests. The Stage 1 image build also compiles and links the same registry source, then its boot entry updates lifecycle state for the early-boot components. CTest validates the JSON inventory against repository files and checks IDs, layers, evidence paths and dependency edges. These are host-side contract checks; they do not replace a freestanding kernel build or QEMU/physical-hardware qualification.

## Delivery sequence

1. **Boot and core memory:** make the firmware handoff, early console, CPU feature policy, IDT, frame allocator and page tables one reproducible boot sequence. Then prove page faults and COW with negative/boundary fixtures.
2. **Preemption and SMP:** qualify context switching, timer/clocksource, interrupt-safe spinlocks, wait queues, IPI/AP startup and cross-core shutdown before enabling preemptive multi-core scheduling.
3. **Process and authority:** connect process address spaces, DABI64 syscall dispatch, executable parsing, credentials and capabilities; validate every user pointer and resource length at the boundary.
4. **Device and storage:** complete device lifecycle, IRQ routing and DMA/IOMMU before exposing bus mastering. Add block I/O, one persistent filesystem, page cache and crash-consistent journal/rollback.
5. **Network and presentation:** finish packet ownership and physical NIC support before claiming end-to-end networking. Qualify HID, framebuffer, compositor, audio DMA and font fallback independently.
6. **Lifecycle and recovery:** add a native service supervisor, panic record persistence, unified multi-core telemetry, watchdogs and atomic last-known-good image switching.

## Acceptance gates

- Every subsystem has one stable ID and one declared owner.
- Dependencies remain acyclic and every source/test path in the catalogue resolves inside this repository.
- Runtime readiness changes only after the owning subsystem's initialization and health checks succeed.
- Kernel code stays freestanding; host validators and tests do not leak hosted dependencies into the kernel image.
- Interrupt/early-boot paths remain bounded and allocation-free unless a reviewed contract explicitly permits otherwise.
- Hardware claims require a named target profile and corresponding build, QEMU or physical-device evidence.
- DABI64, syscall, boot handoff, storage and driver interfaces change only with versioned contracts and regression fixtures.

## Current priority gaps

The largest integration risks exposed by this map are: a proven COW fault path; synchronized preemptive scheduling and SMP/IPI; wait queues and kernel locking; a complete loader/dynamic linker and VDSO; DMA/IOMMU and physical NIC support; persistent block/filesystem/cache/journal paths; and crash-safe update switching. These are the next engineering targets—not functionality that this registry pretends has already shipped.
