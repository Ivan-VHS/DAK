# Duck GPU Fault Guard and Staged Recovery v1

## Purpose

The existing GPU runtime validates resource and command contracts and records a lost-device state. This module adds a bounded recovery state machine above the existing GPU runtime ABI v1. It separates fault classification from target-specific queue, context and device operations and keeps the runtime unavailable until recovery has explicitly resumed.

## Recovery sequence

A supervisor captures a versioned fault event and schedules dak_gpu_fault_guard_begin() plus repeated dak_gpu_fault_guard_step() calls on a serialized worker. Each step invokes at most one driver or resource-notification callback:

1. QUIESCE: stop new submissions and reach a driver-defined safe point.
2. RESET_QUEUE: for a queue timeout, try a bounded reset of the affected queue.
3. REBUILD_CONTEXT: rebuild the affected context after queue reset or context loss.
4. RESET_DEVICE: if narrow recovery failed or the fault is device-wide, invoke a qualified device reset callback or the existing runtime recover callback.
5. INVALIDATE_RESOURCES: after a successful device reset, notify owners and invalidate old resource handles incrementally.
6. RESUME: resume the backend and only then clear runtime.device_lost.

Queue reset attempts are capped at three. Device reset requires both explicit policy approval and the verified DAK_GPU_FEATURE_DEVICE_REMOVED_RECOVERY capability. If reset is denied, unqualified or unavailable, the guard fails closed and leaves the runtime unavailable.

## Resource lifetime

A successful queue/context recovery retains the current resource table. A successful device reset invalidates every pre-reset resource handle, notifies the owner, clears resource records and fence history, and requires clients to recreate and re-upload resources. The guard does not reconstruct GPU memory contents or arbitrary application state.

## ABI and trust boundaries

- The existing GPU ABI v1 and DakGpuBackendOps layout are unchanged.
- Fault-event, policy and callback structures have their own v1 version and exact structure-size checks.
- Queue reset, context rebuild and device reset are operations supplied by a qualified trusted driver adapter. This module does not write MMIO, issue DMA, program clocks or change voltage.
- Device reset is opt-in and capability-gated; failed recovery leaves the device unavailable.
- The API must run in a serialized supervisor/worker context, never in an ISR, hard-fault handler or GPU completion callback. Capture the event there and schedule the worker.
- Caller-owned memory, fixed resource tables, bounded retries, no dynamic allocation and no sleeping.

## Fault routing

| Fault | Initial path | Fallback |
|---|---|---|
| Queue timeout | Quiesce → queue reset → context rebuild | Explicit device reset |
| Context loss | Quiesce → context rebuild | Explicit device reset |
| Device removed | Quiesce → device reset | Fail closed |
| GPU memory fault | Quiesce → device reset | Fail closed |
| Driver failure / unknown | Quiesce → device reset | Fail closed |

## Build and verification

The native/graphics CMake target builds dak_gpu_runtime and dak_gpu_fault_guard. Existing runtime regression tests are registered as dak-gpu-runtime-contracts; the new state-machine suite is dak-gpu-fault-guard-recovery.

The tests use a mock backend. Passing them proves the host-side recovery-policy contract only; it does not prove a real DX12/Vulkan adapter, PCIe reset path, IOMMU behavior, TDR handling or recovery on physical GPU hardware.
