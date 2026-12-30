# Duck native GPU hardware backend

Duck's native graphics hardware target now has separate Vulkan and Direct3D 12 providers. These providers call the installed platform graphics driver and submit real compute work to the selected adapter. They are not GPU emulators and do not replace the vendor's kernel-mode display driver.

## What is implemented

- **Vulkan:** physical-device enumeration, vendor/device IDs, device type, queue-family capabilities, device-local memory heaps, optional memory budget/usage, and PCI domain:bus:device.function when `VK_EXT_pci_bus_info` is supported. Uses a native compute queue, device-local storage buffers, host-visible staging/readback, command buffers, pipeline barriers, fences and timestamp queries.
- **Direct3D 12:** DXGI adapter enumeration, vendor/device/subsystem/revision IDs, adapter LUID, dedicated video memory, local segment budget/usage through `IDXGIAdapter3`, a native compute command queue, upload/default/readback heaps, UAV/resource-state barriers, timestamp queries and a D3D12 fence.
- **Compute workload:** FP32 row-major matrix multiplication. Vulkan compiles `dak_matmul.comp` to SPIR-V with `glslc`; D3D12 compiles `dak_matmul.hlsl` with the platform shader compiler.
- **Direct application API:** `dak_hw_matmul_f32` accepts caller-owned A/B/output buffers and dispatches them to the chosen physical backend. `dak_hw_matmul_benchmark` generates a deterministic workload and calls the same function.
- **Correctness evidence:** after GPU readback, a bounded sample of output elements is checked against a CPU reference and the full output checksum is compared with an independent matrix-sum identity.
- **Duck service integration:** `dak_compute_hardware_provider` enumerates non-software devices and registers them with DAK Compute Fabric. Jobs use a versioned FP32 matrix packet and the common device registry.

## Build

Vulkan is optional and requires the Vulkan loader/development headers plus `glslc`:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON \
  -DDAK_ENABLE_VULKAN=ON -DDAK_ENABLE_D3D12=OFF
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Direct3D 12 is enabled on Windows with the Windows SDK:

```powershell
cmake -S . -B build -A x64 -DBUILD_TESTING=ON `
  -DDAK_ENABLE_VULKAN=OFF -DDAK_ENABLE_D3D12=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

If an SDK/toolchain is absent, that optional backend is skipped and the rest of Duck can still build. The `dak_hardware_backend` library and `dak-gpu-bench` utility are installed with Duck. Compute shaders are installed under `share/duck/shaders`.

## Discover and measure a device

```sh
dak-gpu-bench list all
dak-gpu-bench list vulkan
dak-gpu-bench bench vulkan 0 1024
```

On Windows:

```powershell
dak-gpu-bench list d3d12
dak-gpu-bench bench d3d12 0 1024
```

Device indexes are backend-specific and zero-based. The default benchmark rejects software adapters; `--allow-software` is intended only for CI/reference validation, for example Vulkan lavapipe. The output distinguishes full host-call time, queue-submit/fence time and GPU timestamp time. Kernel GFLOP/s is emitted only when the GPU exposes valid timestamp queries.

The inventory reports **device-local memory** separately from **current memory budget/usage**. On integrated GPUs, device-local memory may be shared system memory; it must not be reported as dedicated VRAM. The budget is dynamic and driver-reported, not a guarantee that a later allocation will succeed.

## PCI and queue reporting limits

The Vulkan PCI BDF is reported only when the physical device exposes `VK_EXT_pci_bus_info`. Direct3D 12 reports a partial PCI location only when SetupAPI finds exactly one display PnP device whose vendor/device/subsystem/revision identity matches the DXGI adapter and whose location string gives a PCI bus/device/function. The standard location string does not necessarily contain the PCI domain, so the CLI marks the domain unknown rather than manufacturing a full BDF. If the mapping is ambiguous or unavailable, the PCI location is marked unavailable.

A PCI bus/device/function location identifies the adapter's PCI topology; a partial Windows location may omit the domain. Neither form proves PCIe generation, negotiated link width or current link speed. Those require a separate OS/driver-specific PCIe link probe and appropriate privileges. Likewise, Vulkan queue-family counts and D3D12 logical queue types are API queue capabilities, not a count of physical GPU execution engines.

## Trust and performance boundaries

The compute shader and its output are real driver-submitted work, but this target is a user-mode backend. It does not program PCI BARs, configure an IOMMU, handle GPU interrupts in the Duck kernel, or implement an NVIDIA/AMD/Intel kernel-mode driver. Kernel-level device lifecycle, isolation and fault recovery remain OS/driver responsibilities.

A benchmark result is specific to the adapter, driver, power/thermal state, matrix size and software build on which it ran. CI's Mesa lavapipe job validates Vulkan dispatch and correctness on a software ICD; it is not evidence of discrete-GPU throughput. A real hardware performance report must be generated on the actual machine with `dak-gpu-bench`.
