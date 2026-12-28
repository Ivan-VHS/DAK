# DAK Three-Core Kernel Architecture v1

The 55 original kernel responsibilities remain individually traceable, but are consolidated into exactly three concrete kernel cores. There is one DAK OS product, one boot path and one subsystem state registry; the three cores are bounded ownership domains, not separate kernels or competing runtimes.

## The three cores

| Core | IDs | Count | Owns |
|---|---:|---:|---|
| **Platform Core** | DAK-KS-001–015 | 15 | Firmware/boot handoff, CPU discovery, exceptions, physical and virtual memory, kernel allocation, page-fault/COW foundation, context switching, scheduling, SMP/clock/idle foundations. |
| **Execution & Trust Core** | DAK-KS-016–030 | 15 | Locking and atomics, sleep/wait primitives, IPC and notifications, privilege transitions, process/address-space isolation, capabilities/ACLs, credentials, bounds validation, syscall dispatch, DABI64, executable loading/parsing and VDSO. |
| **Device & I/O Fabric** | DAK-KS-031–055 | 25 | Bus/device lifecycle, DMA/IOMMU, IRQ routing, firmware delivery, block/VFS/filesystems/caches/journals, packet/NIC/protocol/socket/DNS, HID/display/compositor/audio/fonts, init/services, telemetry/watchdogs/crash and update recovery. |

The complete mapping lives in [\`.architecture/kernel-subsystems.v1.json\`](../../.architecture/kernel-subsystems.v1.json). Every record preserves its original stable ID and layer and adds exactly one authoritative \`core\` owner.

### Platform Core

Owns the machine bring-up path: firmware data, validated boot handoff, early console, CPU and exception setup, physical frame ownership, address translation and the foundations for scheduling/timekeeping. It outputs the owned machine execution environment. Process policy and device protocols do not belong here.

### Execution & Trust Core

Owns the protected execution boundary: synchronization, atomics, IPC, task/process isolation, privilege transitions, capabilities, credentials, user-memory validation, syscall dispatch, DABI64 and executable loading. Every privileged request validates caller, capability, pointer/range, length and ABI version. It cannot start until Platform Core is fully ready.

### Device & I/O Fabric

Owns hardware and system I/O: device discovery/lifecycle, DMA/IOMMU, IRQ routing, storage, filesystems, networking, input, display/composition, audio, font services, service supervision, telemetry and recovery. Device and service operations remain capability-gated. Inventory is not proof of a bound driver, nor is a network protocol implementation proof of a physical NIC path. It cannot start until Execution & Trust Core is fully ready.

## Runtime orchestration

Implementation: \`kernel/subsystems/system.{h,c}\`; stable per-subsystem lifecycle: \`kernel/subsystems/registry.{h,c}\`.

- \`dak_kernel_system_core_for_subsystem()\` maps each of the 55 IDs to one core.
- \`dak_kernel_system_transition()\` validates lifecycle transitions and rejects attempts to start a downstream core before its prerequisite is fully ready.
- \`dak_kernel_system_mark_ready()\` performs \`starting → ready\`, or an explicit retry from failed/degraded through the allowed state transition.
- \`dak_kernel_system_core_snapshot_get()\` reports aggregate core state and counts for declared, starting, ready, degraded and failed members.

A core reports \`failed\` if any member failed, \`degraded\` if any member is degraded, \`ready\` only when every member is ready, \`starting\` when any member has progressed beyond declared, otherwise \`declared\`.

\`\`\`text
Platform Core (001–015)
        ↓ all 15 ready
Execution & Trust Core (016–030)
        ↓ all 15 ready
Device & I/O Fabric (031–055)
\`\`\`

The coordinator is fixed-capacity and allocation-free. Bootstrap is single-writer. Before SMP transitions are enabled, callers must add external serialization; the early-boot coordinator does not introduce locks into the interrupt path.

## Stage 1 integration

The freestanding Stage 1 image compiles and links the same registry and three-core coordinator sources used by the host CMake target. \`kernel/boot/entry.c\` initializes the coordinator and marks the early console, validated firmware/boot handoff, exception IDT, physical frame allocator and live page-table manager ready only after their checks succeed. It prints one aggregate state line for each core.

This is deliberately partial bring-up: Stage 1 advances Platform Core only. The other Platform members remain declared until their real initialization is wired. Execution & Trust and Device & I/O do not become ready because the coordinator exists.

## Maturity and evidence

| Label | Meaning |
|---|---|
| \`partial-source\` | Relevant implementation source exists; complete runtime and hardware qualification are not established. |
| \`contract-only\` | An adjacent contract or policy exists; a dedicated implementation was not identified. |
| \`planned\` | No dedicated implementation or contract was identified in the inspected kernel tree. |

The catalogue separates \`runtime_integration\` from \`hardware_qualification\`. Source presence, host tests and aggregate readiness are not interchangeable with physical-device qualification.

## Build and verification

The root CMake graph builds \`dak_kernel_system\` as a C11 static library, runs the three-core orchestration tests and validates the exact 55-entry ownership partition, all source/evidence paths and the dependency graph. The freestanding ISO builder compiles and links \`system.c\` into the kernel image.

Host tests cover ownership partitioning, prerequisite gates, aggregate state, failed-core reporting, retry and invalid input/transition handling. A CI CTest pass and QEMU boot remain separate evidence gates.

## Completion gates

1. Platform Core: prove timer/preemption, SMP/AP startup and safe synchronization; then qualify page-fault/COW and memory lifecycle.
2. Execution & Trust Core: prove ring-3 entry/return, user-pointer validation, process isolation, capability enforcement, loader relocations and ABI conformance.
3. Device & I/O Fabric: qualify DMA/IOMMU and IRQ routing before bus mastering; connect real block/filesystem and NIC paths; qualify HID/display/audio; then prove crash-safe service and image recovery.

No core may bypass its prerequisite, and no subsystem may be marked ready before its owning initialization and health checks succeed.
