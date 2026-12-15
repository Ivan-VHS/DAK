# Hardware, memory and storage performance target v1

**Status:** engineering target; universal performance claims are not yet demonstrated.

## Objective

Make Duck competitive on the same physical machine, with a target of at least **4× improvement** over the measured reference OS on selected, reproducible memory and storage workloads. Report throughput and latency separately. Do not infer a 4× result from allocator micro-optimizations alone.

The comparison must use the same CPU, RAM configuration, storage device and firmware, filesystem, workload, queue depth, power mode, and cache state. Publish raw runs, median, p95/p99 latency, and variance.

## Current implementation boundary

The Stage 1 image built by `boot/build-iso.sh` includes the frame allocator, page-table manager, and x86-64 paging takeover. Its explicit source graph does not yet include NVMe, AHCI/SATA, USB mass-storage, or virtio block drivers, nor a persistent filesystem/block layer. The current VFS prototype in `kernel/src/vfs.c` is a fixed in-memory store and is not a physical-device benchmark.

Consequently, Stage 1 can be optimized and tested for memory-frame management, but physical storage throughput cannot honestly be claimed until the corresponding driver and block-I/O path exist.

## Memory workstream

1. Keep frame allocation and release bounded and predictable; avoid copying the full allocator ledger on each operation.
2. Keep hot-path checks constant-time where counters and capacities suffice. Run full interval/ledger audits at initialization, in diagnostics, and in tests.
3. Keep audit complexity linear in the number of free ranges plus allocated extents.
4. Add benchmark coverage for allocation/free throughput, contiguous-run search, fragmented maps, zero-fill bandwidth, page-table construction, page-fault cost, and memory-copy bandwidth.
5. Profile cache locality, TLB behavior, huge-page coverage, DMA mapping overhead, and NUMA placement before adopting more complex allocators.

## Physical-level primitives now present on the working branch

- **DMA32 frame allocation:** `dakos_frame_allocator_allocate_dma32` returns a contiguous run whose complete physical extent stays below 4 GiB. The general allocator remains able to use frames above 4 GiB. This is a buffer-allocation primitive for legacy 32-bit DMA devices, not proof of a working device driver.
- **2 MiB page mapping:** `duckos_page_table_map_2m` creates a large-page leaf without allocating a 4 KiB leaf table. A later 4 KiB map/protect/unmap can split that large mapping while preserving neighboring translations. The API is opt-in; the kernel's general memory policy must still identify aligned, contiguous, eligible ranges and select large mappings.
- **Allocator hot path:** allocation/free no longer clone the full allocator struct; the deep accounting checker uses a linear cross-ledger walk.

These primitives are deliberately capability-scoped. A 2 MiB mapping is not automatically suitable for DMA, device memory, write-combining, or executable mappings. Cache attributes, ownership, IOMMU translation, pinning and device-specific address limits remain explicit responsibilities of the eventual mapping/driver layer.

## Storage workstream

Bring up and qualify independent backends for NVMe, AHCI/SATA, USB mass-storage (BOT/UASP), and virtio-blk where the platform exposes them. Keep device-specific behavior behind one block-I/O contract.

Prioritize asynchronous submission/completion, queue-depth control, interrupt moderation, DMA-safe scatter/gather, request merging, aligned transfers, write coalescing, cache policy, and explicit flush/barrier semantics. Preserve correctness under device removal, timeout, reset, and power-loss recovery. Do not enable write-back caching without a valid durability contract.

Benchmark sequential read/write, random 4 KiB read/write, mixed workloads, metadata-heavy filesystem operations, queue-depth sweeps, cold/warm cache, and durable writes including flush. Report MB/s, IOPS, CPU cycles per I/O, p50/p95/p99 latency, and CPU utilization.

## Acceptance criteria

A workload passes the 4× target only when Duck demonstrates either:

- at least 4× the reference throughput for the same work; or
- no more than one quarter of the reference latency for the same work.

A result is valid only when correctness, data integrity, and durability checks pass and the result repeats across multiple runs. Report regressions and workload-specific wins; do not average unrelated workloads into one headline number.

## Current change

The frame allocator hot path is being reduced from full-object snapshots plus repeated deep validation to bounded in-place interval updates with constant-time metadata checks. The explicit accounting validator remains available and now checks cross-ledger overlap with a merge-style linear walk. A fragmented-map regression test exercises 128 free extents and up to 256 allocated extents.

This is a targeted reduction in allocator overhead, not evidence that Duck is already 4× faster than Linux, Windows, or another operating system.