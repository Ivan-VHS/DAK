# DAK GPU Render & Compute HAL/RHI v1

## Purpose
DAK owns the OS boundary for GPU resource lifetime, command submission, presentation and device recovery. Reaper owns portable tensor operations and feature/pipeline descriptions. This module connects those contracts to a driver selected by the OS without embedding vendor SDK code in the kernel.

## Implemented native boundary
- include/dak/graphics/gpu_runtime.h defines a versioned backend ABI and a 64-bit capability vocabulary.
- native/graphics/gpu_runtime.c validates ABI/capability gates, tracks bounded resource handles and states, records barriers/dispatch/draw/ray commands, submits command lists and checks monotonic fence values.
- Descriptor allocation is bounded and host-testable.
- Shader compilation and ray-pipeline creation route through optional backend callbacks and require explicit advertised capabilities.
- Swap-chain, V-Sync, VRR and HDR/Rec.2020-PQ requests are validated before presentation.
- Device-loss recovery invalidates all pre-loss resource handles; callers must recreate them after recovery.

## Backend contract
A DX12 or Vulkan adapter supplies DakGpuBackendOps, DakGpuDeviceInfo and callbacks for resource creation/destruction, submission and fence waits. Shader compilation, ray-pipeline creation, presentation and recovery are optional callbacks. The adapter owns API translation, driver synchronization, memory residency, descriptor writes, PSO/SBT lifetime, compiler diagnostics and platform SDK integration.

A device/driver must not advertise a feature merely because the API or vendor has a corresponding name. The device profile includes a capabilities_verified gate; feature checks remain closed until an adapter explicitly marks its probe and qualification complete. Each feature bit is a qualified capability. The reference/mock backend used by tests is not a hardware implementation.

## Resource and synchronization rules
- Caller-owned runtime and command-list storage; no global mutable state or implicit heap allocation.
- Resource table and command list have fixed capacities.
- Every resource state transition is explicit through a barrier command.
- Dispatch requires a compute queue and an unordered-access resource when one is named.
- Ray dispatch requires a verified acceleration-structure resource and complete RT capability set.
- Buffer copies identify both source and destination handles, enforce copy-source/copy-destination states and stay within both declared byte sizes.
- Command lists are revalidated at submit time; manually corrupted commands, invalid queue types and state mismatches are rejected before reaching the backend.
- Fence values must be strictly increasing. A backend returning DEVICE_LOST marks the runtime lost; a stale/duplicate fence after submit also forces device-lost state because execution status is ambiguous.
- Recovery clears old resource handles and fence history. Resource descriptors must be recreated and uploaded again.

## Feature coverage
Capabilities include tensor/AI precision, temporal history, motion/depth, super-resolution/frame generation/denoising, RT/BVH and shader stages, DXIL/SPIR-V, root signatures, descriptor heaps, queues/fences/barriers, committed/placed resources, swap-chain/presentation, RTV/DSV/SRV/UAV, mesh/amplification shaders, VRS, DirectStorage, multithreaded recording, GPU timers/power telemetry/RT affinity, HDR/tone mapping/post-processing/GI, reflections/shadows, frustum/occlusion culling, streaming/sampler feedback, BCn/ASTC, async compute, low latency, multi-GPU, hardware encode, reflection, PSO cache, recovery/debug/Pix timings.

The current C ABI exposes the foundational execution boundary. Advanced operations present only as feature bits remain unsupported until a concrete callback/driver implementation and hardware qualification tests are added.

## Build and tests
The C11 library is dak_gpu_runtime; callback-backed tests are registered as dak-gpu-runtime-contracts. Reaper policy tests are in policy/specs/gpu/render_compute_tests.rpr and run in the existing Reaper contract workflow.

## Not claimed
This version does not enumerate PCI devices, map MMIO, allocate IOMMU domains, submit real DX12/Vulkan work, implement BVH construction, compile DXIL/SPIR-V itself, run DirectStorage, control clocks/voltage, access PIX or encode video. Those are target-specific adapter projects.
