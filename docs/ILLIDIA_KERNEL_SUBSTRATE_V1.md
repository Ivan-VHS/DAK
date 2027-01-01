# DAK Game Substrate — Illidia kernel-facing contract v1

## Purpose and boundary

This document specifies the kernel-facing primitives that may eventually improve game scheduling, synchronization and communication on DAK. It is a contract, not an implementation claim. The current DAK kernel remains an experimental x86_64 Stage-1 foundation; the interfaces below are **specified-not-integrated**, and GPU command submission is **not implemented**.

Illidia remains an unprivileged host-side launcher. It must not obtain raw kernel authority, load drivers, alter scheduler policy globally, or implement Windows/DirectX compatibility inside the kernel.

## Ownership

| Component | Owner | Required boundary |
|---|---|---|
| GameSync | DAK kernel execution core | Small synchronization object ABI with capability-checked handles |
| GameQoS | DAK scheduler | Unprivileged hints; kernel owns effective scheduling policy |
| GameIPC | DAK IPC core | Bounded shared rings and object/handle transfer |
| GPU submission | DAK device/I/O fabric | Not implemented; driver and API translation remain user-space |
| GameWeave | Illidia user space | Builds dry-run graphs and explains provider selection |
| CPU/Windows/graphics bridges | DuckBridge + upstream providers | Wine/Proton, Box64/QEMU (current detection), Vulkan, DXVK, VKD3D-Proton; FEX is a future adapter |

## DABI-GAME-SYNC/1

Proposed operations: event create/set/reset, mutex create/release, semaphore create/release, wait-one and wait-many with bounded timeout.

Required invariants:

- Every handle is process-scoped and capability-checked.
- Wait-many is atomic with respect to the selected object set.
- Wait timeouts use the kernel monotonic clock.
- Owner death and abandoned synchronization objects have explicit results.
- Handle count, wait count and timeout values have hard bounds.
- No user pointer is retained after the syscall returns.
- Cancellation and process exit release wait registrations deterministically.

This is a DAK-native synchronization ABI. A future Wine adapter may map operations into it, but semantic compatibility with all Windows NT wait behavior requires separate conformance work.

## DABI-GAME-QOS/1

Profiles: `balanced`, `low-latency`, `frame-stable`, `background`, `compilation`.

Proposed operations: set process hints, set thread hints and query effective policy.

Hints may express latency sensitivity, expected burst duration, background status and bounded CPU-affinity preference. Hints are not priority grants. The kernel retains authority to enforce fairness, CPU budgets, thermal policy, memory pressure and foreground responsiveness. No application can force system-wide priority escalation or monopolize CPUs.

## DABI-GAME-IPC/1

Proposed operations: create/map shared ring, signal event, transfer a capability-bearing handle and publish bounded telemetry.

Required invariants:

- Ring capacity and message size are fixed at creation and bounded.
- Producer/consumer sequence numbers are monotonic and overflow-checked.
- Shared mappings are per-process and validated against the capability table.
- A process exit invalidates its handles and releases mappings.
- Cross-process messages contain offsets/handles, never raw pointers.
- Backpressure and queue-full results are explicit.

## DABI-GPU-SUBMIT/1 — future interface only

Potential objects: GPU memory allocations, command buffers, submission queues and fences. This interface is **not implemented**. It must not be exposed until DAK has a qualified device lifecycle, DMA/IOMMU ownership, memory pinning, context isolation, reset recovery, fence lifetime and driver ABI.

Vulkan, OpenGL, DXVK and VKD3D-Proton remain user-space interfaces. DirectX translation does not belong in the kernel.

## Illidia interaction

GameWeave may report the maturity of these contracts in diagnostics:

- GameSync: `specified-not-integrated`
- GameQoS: `specified-not-integrated`
- GameIPC: `specified-not-integrated`
- GPU submission: `not-implemented`

No Illidia launch option may claim these facilities are active until the kernel provider is implemented, ABI conformance tests pass, and a target boot/runtime integration test proves enforcement.

## Conformance before implementation maturity

Before promotion, the kernel work must include ABI layout/version tests, permission denial tests, integer-overflow and timeout tests, process-exit cleanup, scheduler fairness stress, shared-memory lifecycle tests and hardware/driver qualification where applicable. A host-side mock is useful for unit tests but does not prove kernel enforcement.
