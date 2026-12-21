# DAK GPU Render & Compute — Design

## Intent
Add the DAK-owned system boundary for connecting Reaper portable tensor/render contracts to qualified graphics drivers.

## Goals
- Version the HAL/RHI ABI and capability set.
- Manage bounded GPU resources and explicit resource-state transitions.
- Submit bounded command lists and enforce monotonic fences.
- Gate shader compilation, ray-tracing pipeline, presentation and device recovery through backend capabilities and callbacks.
- Keep hardware effects behind an OS-provided adapter.

## Non-goals
No in-kernel vendor driver, PCI discovery, MMIO, IOMMU implementation, DXIL/SPIR-V compiler, DirectStorage engine, actual GPU execution, clock/voltage control or video encoder is included.

## Approaches
1. Direct vendor APIs in the kernel: rejected because it violates driver ownership and testability.
2. Capability-only metadata without executable boundary behavior: rejected because it cannot validate resources or command ordering.
3. Bounded C11 HAL/RHI contract with backend callbacks plus Reaper policy: selected; it gives DAK an executable OS-owned boundary while allowing separately qualified DX12/Vulkan adapters.

## Constraints
- Preserve DAK C11 for the native core.
- No implicit allocation; bounded arrays only.
- Unknown/unverified capabilities fail closed.
- Device recovery invalidates all old handles.
- Hardware support is not claimed without hardware-in-the-loop evidence.
