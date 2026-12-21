# DAK Compute Fabric v1

**State: implemented host-testable broker foundation; hardware, isolation and virtualization providers remain future work.**

## Implemented contracts

| DCF subsystem | Responsibility | Evidence in v0.1 |
|---|---|---|
| Provider Registry | Versioned, bounded device/provider table | Fixed 32-device registry; duplicate and ABI checks |
| Capability Gate | Required-feature admission | Bitmask validation and deterministic selector |
| Dispatch ABI | Tenant-scoped job submission | Versioned job/result structures and provider callback |
| DMA Gate | DMA/IOMMU capability and alignment preconditions | Callback-only map/unmap contract |
| Workload Policy | Resource and authority budget validation | Memory, CPU time, process/file and network limits |
| Event Journal | Bounded device/job observability | Sequence-numbered ring with dropped-event accounting |

## Non-claims

DCF v0.1 does not enumerate PCI/PCIe, ACPI, SMBIOS or Device Tree; discover real hardware; map MMIO; configure MSI/MSI-X; pin physical pages; program an IOMMU; implement DMA engines; load drivers; start microVMs; run eBPF/XDP; or implement io_uring. Those require kernel services and hardware-specific providers.

A policy struct does not enforce cgroups v2, Seccomp, Landlock, eBPF-LSM, TEE isolation, confidential compute, remote attestation, memory tagging or CHERI bounds. The capability bits are negotiation metadata until backed by independently verified providers. RDMA, GPUDirect, CXL and coherent accelerator memory remain provider work.

## Planned system tracks

1. **Discovery and drivers:** PCIe enumeration, ACPI/SMBIOS/DT handoff, MMIO resource ownership, interrupt routing, USB/xHCI, NVMe/AHCI, GPU, network, HID and audio provider adapters.
2. **Memory and interconnect:** DMA pin/map lifecycle, IOMMU domains, zero-copy buffers, peer memory, RDMA, CXL memory pools and accelerator coherency.
3. **Isolation and execution:** process capability broker, WASM component host, microVM/unikernel launch contracts, virtio devices and multi-tenant quotas.
4. **Kernel fast paths:** eBPF-style verified program ABI, XDP packet hooks, asynchronous I/O rings, tracepoints and continuous profiling.
5. **Trust and verification:** measured boot, remote attestation adapters, hardware-backed confidential-memory providers, tagged memory, capability pointers, reproducible builds, SBOM, SLSA and artifact signing.
6. **Operations:** immutable deployment profiles, atomic updates, edge execution, telemetry, OpenTelemetry export and energy-aware placement.

## Build proof

The native subproject registers `dak-compute-fabric` with CTest. Test success verifies the broker's host contract only; it does not verify a live kernel driver, physical DMA, an IOMMU or hypervisor isolation.
