# DAK Kernel Resource Automations v1

**Status:** freestanding C11 policy engine integrated into the x86_64 Stage 1 source and boot graphs. The boot path evaluates the real early frame-allocator counters in observe-only mode. No reclaim, scheduler, I/O, network, or device adapter is registered by this milestone.

## Native implementation

- ABI: \`kernel/include/duckos/resources.h\`.
- Policy engine: \`kernel/resource/resource_manager.c\`.
- Regression suite: \`tests/test_resource_manager.c\`.
- Boot integration: \`kernel/boot/entry.c\`.
- Build integration: root CMake and \`boot/build-iso.sh\`.

The manager uses fixed-size descriptors, no dynamic allocations, monotonically sequenced samples, input validation, and a single-writer contract. Pressure increases immediately; pressure decreases by one level only after the configured number of consecutive recovery samples.

## Implemented decisions

Memory pressure is calculated from actual frame-allocator free/total page counts. The default free-page watermarks are 20% (elevated), 10% (high), and a 5% protected reserve (critical). CPU, I/O, network and thermal pressure can raise the overall level only when a provider marks that metric valid.

The engine emits policy hints for preserving the kernel reserve, clean-cache reclaim, DAK-owned background worker throttling, background I/O batching, network backpressure and deferring background sync. These are bounded recommendations; they do not claim that a page reclaim daemon, scheduler quota engine, block layer or network stack already exists.

Subsystem state uses two masks: \`known_subsystems\` and \`available_subsystems\`. An unavailable subsystem is considered absent only when its known bit is set. Unknown RTC, high-resolution timer, IOMMU, security accelerator and virtualization capabilities remain unknown and do not trigger a fallback.

At Stage 1 boot the repository's explicit source graph has no swap backend, network stack, block driver, GPU acceleration driver or service supervisor. The boot policy therefore selects no-swap, offline, volatile-log, CPU-render and on-demand-service fallback profiles where appropriate. A framebuffer is marked available only when Limine supplied a validated framebuffer; ACPI and SMBIOS availability comes from the read-only firmware inventory.

## Safety boundaries

- Reclaim is a hint only. The current frame allocator has no safe general-purpose page eviction, page-cache, anonymous-memory, swap or compaction subsystem.
- Worker throttling is scoped to DAK-owned non-critical work. No arbitrary user process is frozen or reprioritized.
- No filesystem writeback interception, storage discard, network packet filter, TCP congestion controller or multipath failover is claimed.
- Missing GPU acceleration selects a CPU-render fallback profile; it does not create a GPU driver or software rasterizer.
- Missing block I/O selects a volatile logging policy; the full persistent/volatile logging backend is a separate implementation.
- Hardware power/thermal controls remain under AETHER-2X and its capability-bearing adapter boundary. No MSR, ACPI control register, voltage or device register is written here.
- The resource manager starts without an adapter and automatic policy application is disabled. Evaluation is safe and useful in observe-only mode; applying a decision without a qualified adapter returns unsupported.

## Verification

The host regression suite covers default observe-only behavior, memory watermarks, hysteresis, CPU/thermal pressure escalation, explicit missing versus unknown subsystems, stale samples, malformed input, adapter failure rollback and invalid configuration.

A passing host build does not establish ISO/QEMU or physical hardware qualification. Those remain separate build and test gates.
