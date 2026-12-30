# DAK Compute Fabric (DCF) v0.2

DCF is a freestanding-friendly C11 device and execution broker for DAK. It owns the ABI boundary between compute clients, providers, memory/DMA services and isolated workloads. It does not claim to contain hardware drivers or a hypervisor.

## Implemented

- Fixed-capacity provider registry with versioned descriptors and no heap allocation.
- Capability negotiation and deterministic device selection.
- Provider dispatch ABI with explicit input/output lengths and tenant identity.
- DMA map/unmap gates requiring both DMA and IOMMU capability declarations, alignment checks and provider callbacks.
- Sandbox resource-policy validation for memory, CPU time, process/file limits, network policy and DMA authority.
- Bounded event ring with sequence numbers and explicit dropped-event accounting.
- Host C11 CTest suite.
- Optional DAK root-build integration with the pinned Pytyliki submodule: a local, synchronous FP32 CPU matrix-multiply provider. It consumes caller-owned buffers, uses the Pytyliki tiled kernel and needs no network, DMA or device privileges.

## Offline CPU provider

When `ecosystem/Pytyliki/src/offline_tensor.c` is available, the DAK root build creates `dak_compute_pytyliki_cpu_provider`. A service may register it with `dak_cf_register_pytyliki_cpu` and submit a `DAK_CF_JOB_MATMUL_F32` packet. The request format is versioned and bounded; output storage and the provider's memory admission budget are supplied by the caller.

This is a genuine local CPU execution path. It is not a GPU emulator and does not offer top-end discrete-GPU throughput. The descriptor advertises only `CPU_REFERENCE` and `TENSOR`; it does not claim SIMD, VRAM, graphics, ray tracing or DMA.

## Build and test

Root DAK build (with the Pytyliki submodule initialized):

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Standalone broker tests:

```sh
cmake -S native/compute-fabric -B build-compute-fabric -DCMAKE_BUILD_TYPE=Release
cmake --build build-compute-fabric --parallel
ctest --test-dir build-compute-fabric --output-on-failure
```

## Integration boundary

A PCI/PCIe, VirtIO, remote, WASM or host provider registers a descriptor only after its owning discovery/driver layer validates the device. The broker does not enumerate PCI, parse ACPI/DT, configure BARs, pin pages, program an IOMMU, submit real DMA, manage interrupts, or execute device commands by itself.

The sandbox policy is a validation contract, not an enforcement engine. Actual process, memory, syscall, filesystem, network and device isolation must be provided by DAK's kernel authority boundary or a qualified host runtime. Confidential-memory and remote-attestation capability bits are declarations only; setting them does not create a TEE, SGX, TDX, SEV-SNP, MTE or CHERI boundary.

## Relationship to Reaper and Pytyliki

Reaper Compute Fabric supplies the portable graph, tensor, autodiff, quantization, KV-cache and reference-inference primitives. Pytyliki owns bounded native CPU mechanisms, including the tiled FP32 reference kernel. DCF supplies device registration, capability admission, provider dispatch and system-resource policy. Future Vulkan, Direct3D, ROCm, SYCL or NPU providers need device-specific implementation and qualification tests before they may advertise hardware acceleration.
