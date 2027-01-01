# HYR runtime host adoption — DAK v1

**Owner:** DAK user-space platform  
**Consumer:** HopeYouRise (HYR)  
**Status:** host-integration contract; this document does not claim a completed worker pool or GPU renderer.

## Ownership

DAK is the host authority for clocks, sessions, normalized input, window/surface lifetime, worker execution, device discovery and graphics-provider dispatch. HYR remains a reusable engine library. The DAK Game Engine Core remains authoritative for DAK-hosted worlds; the DAK → HYR bridge exports generation-qualified, read-only render snapshots.

## Scheduler binding

HYR already builds a deterministic system DAG and emits topological batches. The DAK worker provider consumes those batches:

1. Validate the world/session generation and the batch revision.
2. Confirm that each job's declared read/write set is disjoint from concurrently scheduled jobs.
3. Enqueue only members of the same dependency-ready batch.
4. Join the batch at a barrier; collect job receipts by stable system ID, never by completion order.
5. Commit world-visible outputs in deterministic order. On cancellation or capacity failure, reject the affected batch before partial authoritative mutation.

The provider API should expose bounded queue admission, work stealing, worker affinity hints, cancellation tokens, shutdown/drain and telemetry. A job stealing another worker's task must not bypass its dependency state or declared resource ownership. The host owns threads and synchronization primitives; HYR does not spin up a hidden thread pool.

## Fibers / cooperative tasks

Implement fibers first as a DAK host facility for I/O and long-lived platform tasks. Do not suspend inside a rollback-critical HYR fixed-step system until deterministic continuation semantics, safe suspension points, cancellation, stack budgets and replay behavior are proven. A fiber is not a replacement for the fixed-step scheduler.

## HAL surface

Version the host capability table for monotonic time, normalized input, surface acquire/release/present, storage streams, worker dispatch, GPU provider discovery and device-loss notifications. Every optional capability has an explicit absent/unsupported result. No capability descriptor is a permission by itself; host-issued handles and DAK policy remain authoritative.

## Rendering and RHI

DAK's graphics provider layer owns Vulkan/D3D12 device creation, queues, surfaces, resource allocation, barriers, swapchain lifecycle and device loss. HYR should submit renderer-neutral pass/resource intent. DAK validates the pass graph against the provider's supported features before execution. The CPU renderer remains the reference path and must not be described as a GPU backend.

## Integration invariants

- No kernel calls or privileged driver loading from HYR.
- No second mutable HYR world for a DAK-authoritative match.
- No GPU submission from a Reaper policy descriptor.
- Provider generations qualify every device and resource handle.
- Shutdown drains jobs and releases surfaces/resources before the host session closes.

## Qualification

Required tests: queue saturation, dependency-cycle rejection, resource conflict rejection, deterministic receipt order under randomized worker completion, cancellation and shutdown, stale session/device generation, surface resize/device loss, and provider capability mismatch. Promote a backend only after real target-device smoke tests.
