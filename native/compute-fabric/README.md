# DAK Compute Fabric (DCF) v0.1

DCF is a freestanding-friendly C11 device and execution broker for DAK. It owns the ABI boundary between compute clients, providers, memory/DMA services and isolated workloads. It does not claim to contain hardware drivers or a hypervisor.

## Implemented in this increment

- Fixed-capacity provider registry with versioned descriptors and no heap allocation.
- Capability negotiation and deterministic device selection (capability count, memory size, then stable device ID tie-break).
- Provider dispatch ABI with explicit input/output lengths and tenant identity.
- DMA map/unmap gates requiring both DMA and IOMMU capability declarations, alignment checks and provider callbacks.
- Sandbox resource-policy validation for memory, CPU time, process/file limits, network policy and DMA authority.
- Bounded event ring with sequence numbers and explicit dropped-event accounting.
- Host C11 CTest suite.

## Build and test

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Integration contract

A PCI/PCIe, VirtIO, remote, WASM or host provider registers a descriptor only after its owning discovery/driver layer validates the device. A provider must implement the declared callbacks. The broker does not enumerate PCI, parse ACPI/DT, configure BARs, pin pages, program an IOMMU, submit real DMA, manage interrupts, or execute device commands by itself.

The sandbox policy is a validation contract, not an enforcement engine. Actual process, memory, syscall, filesystem, network and device isolation must be provided by DAK's kernel authority boundary or a qualified host runtime. Confidential-memory and remote-attestation capability bits are declarations only; setting them does not create a TEE, SGX, TDX, SEV-SNP, MTE or CHERI boundary.

## Relationship to Reaper

Reaper Compute Fabric supplies the portable graph, tensor, autodiff, quantization, KV-cache and reference-inference primitives. DCF supplies device registration integration points, capability admission, provider dispatch and system-resource policy. Backend providers will be added only with device-specific qualification tests.
