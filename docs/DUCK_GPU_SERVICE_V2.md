# Duck GPU system service v2

**OS owner:** Duck (DAK)  
**Policy owner:** Reaper  
**API providers:** Pytyliki NVIDIA CUDA Driver API / AMD ROCm HIP / Vulkan / Direct3D 12 adapters

## Responsibility

The Duck GPU service is the kernel/system-side broker for process-owned GPU device, resource and fence handles. It composes the existing DAK capability ledger with a trusted host-provider vtable. It does not contain a vendor driver, bypass a vendor kernel driver, map arbitrary physical addresses, or run graphics shaders in kernel mode.

## CMake integration

The C11 target is dak_gpu_service. It is linked to dak_capability_ledger and exported by the Duck boot/system contract target. Host tests build it without requiring a GPU SDK or device.

Build and test:

~~~sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure -R dak-gpu-service-capability-contracts
~~~

## Capability contract

Every request binds to a caller principal (task ID and generation), a GPU device stable identity and generation, and a process-owned resource or fence handle. The service reserves capability-ledger operations before calling the host adapter and commits consumed bytes/operations after success.

| Operation | Capability right | Resource scope |
|---|---|---|
| Device discovery/publication | Kernel authority only | Adapter identity and generation |
| Resource allocation | DAK_CAP_WRITE | DAK_RESOURCE_GRAPHICS, device object ID/generation, requested byte range |
| Resource release | DAK_CAP_MANAGE | Device object and caller-owned resource handle |
| Command submission | DAK_CAP_SUBMIT | Device object, caller-owned buffers, bounded command bytes |
| Fence wait | DAK_CAP_OBSERVE | Device object and caller-owned fence handle |

Resource and fence handles are opaque slot/generation pairs. Handles from another process, another device generation or a retired resource slot are rejected. Fences are service-owned handles bound to the process and device generation; the native fence identifier is not exposed to user code.

## Provider boundary

The host adapter receives a device descriptor, caller-owned native resource IDs and a bounded command payload. Before it calls Vulkan, CUDA, AMD HIP or Direct3D, it remains responsible for revalidating API handles, resource ranges, command-specific state, adapter/device generation, deadlines, synchronization and device loss. Reaper route selection is policy, not authorization.

The first broker increments include a provider-neutral resource create/destroy and submit/wait path. A production host adapter still needs explicit registration for each supported provider, a command envelope with typed graphics/compute operations, device-loss recovery and compositor/swapchain ownership. No fake adapter is treated as a live driver.

## Safety and maturity

Implemented: C11 broker API, capability reservation/commit, process identity checks, device/resource generation checks, bounded resource/command ceilings, host-provider callbacks, owner-bound fences and native fake-host tests.

Not implemented: PCI enumeration, kernel-mode vendor drivers, MMIO/DMA mapping, GPU interrupt handling, firmware/clock/voltage control, shader compilation, compositor integration, or end-to-end execution on a physical GPU. Those require qualified platform drivers/providers and hardware test evidence.

All GPU operations are deny-by-default. A caller does not gain a device capability by guessing a handle or submitting a Reaper policy result.