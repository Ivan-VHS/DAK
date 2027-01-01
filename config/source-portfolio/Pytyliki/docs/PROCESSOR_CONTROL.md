# Pytyliki Processor Control Policy

**Status:** Reaper CI policy plus native C11 topology, load-planning, evidence and operation-admission library. The supported host-control path includes reversible affinity for the calling thread.  
**Runtime owner:** Pytyliki C11.  
**Policy owner:** Reaper.

## Purpose

This subsystem separates read-only processor inventory from explicit, narrowly scoped host control. The supported actuator is per-thread CPU affinity for a bounded benchmark run. Pytyliki does not change the process-wide CPU set or disable CPUs system-wide.

## Native C11 API

- `pl_processor_control_topology_validate` — unique logical IDs, online count and topology-generation validation.
- `pl_processor_control_select_worker` — deterministic least-loaded online CPU selection constrained by an affinity mask.
- `pl_processor_control_partition` — balanced, remainder-preserving task partition.
- `pl_processor_control_metric_validate` and `pl_processor_control_metrics_comparable` — bounded samples with provider, metric, unit, workload, timestamp and evidence-mode provenance.
- `pl_processor_control_revision_admit` — monotonic generation, ABI, digest, passing evidence, signature, safe-point and rollback checks.
- `pl_processor_control_operation_admit` — admits bounded inventory/measurement/report operations and explicitly requested affinity; rejects privileged tuning and firmware operations.
- `pl_tr_affinity_query_current` — reports the current thread's OS-permitted processor group and logical-CPU set.
- `pl_tr_affinity_preview` — verifies that a target CPU is already permitted for the calling thread.
- `pl_tr_affinity_apply_current` — narrows only the calling thread to one permitted logical processor and stores the previous affinity in a caller-owned lease.
- `pl_tr_affinity_restore_current` — restores the saved affinity on the same thread and invalidates the lease after success.

- `pl_processor_control_topology_validate` — unique logical IDs, online count and topology-generation validation;
- `pl_processor_control_select_worker` — deterministic least-loaded online CPU selection constrained by an affinity mask;
- `pl_processor_control_partition` — balanced, remainder-preserving task partition;
- `pl_processor_control_metric_validate` and `pl_processor_control_metrics_comparable` — bounded samples with provider, metric, unit, workload, timestamp and evidence-mode provenance;
- `pl_processor_control_revision_admit` — monotonic generation, ABI, digest, passing evidence, signature, safe point and rollback checks;
- `pl_processor_control_operation_admit` — permits bounded inventory/measurement/profile/report operations and explicitly requested current-thread affinity; rejects frequency, voltage, firmware, MSR and driver changes without a qualified backend.

The native test is `tests/test_processor_control.c`, registered in CMake/CTest as `processor-control-c11-tests`.

## Ownership

- **Pytyliki C11** remains authoritative for CPUID/inventory collection, operating-system state checks, measurements, profile import, folded-stack analysis, flamegraphs, source diagnostics, current-thread affinity preview/apply/restore and native ABI behavior.
- **Reaper** validates descriptors, evidence, compatibility and lifecycle policy in CI. Its parser is not copied into Pytyliki and its policy engine is not an application runtime dependency.
- **DAK** owns future kernel-side scheduling, AP startup, interrupt routing, privileged CPU state and native core lifecycle.
- **The host operating system** retains ownership of the scheduler, process-wide CPU policy and all hardware configuration beyond the scoped affinity request.

## Control model

The only active host-control operation in v1 is an explicit `SET_AFFINITY` request made by the user for the benchmark thread. The operation is bounded to one Workbench suite, can target only a processor in the thread's existing OS-permitted set, and saves the previous setting before applying the new one. The suite restores that setting before reporting success. If restoration fails, the suite exits with an error instead of claiming success.

The following operations remain denied: frequency/boost or voltage changes, power-limit changes, fan curves, BIOS/UEFI or firmware writes, microcode updates, MSR/port/MMIO writes, DMA control, interrupt routing, driver installation, process-wide CPU-set changes and system-wide CPU offlining. No request is translated into a shell command or privileged service call.

## Evidence model

A processor snapshot reports identity, topology, memory, ISA capabilities and the calling thread's allowed CPU set. An affinity-enabled measurement report records whether affinity was requested, the processor group and logical CPU selected, and whether restoration succeeded.

A benchmark result belongs to one machine, build, workload, affinity setting and run. Compare like-for-like runs only. A successful affinity operation confirms that the operating system accepted the thread placement; it does not guarantee a fixed clock, exclusive core ownership, thermal headroom or a performance improvement.

## Acceptance gates

- Snapshot cardinality and online/logical count consistency.
- Affinity target appears in the OS-reported allowed set before apply.
- Affinity apply narrows only the calling thread to the selected CPU.
- Lease restoration occurs on the owning thread and restores the exact prior processor set.
- Double apply, double restore, unsupported platform and invalid target requests fail closed.
- Frequency, voltage, firmware, MSR, driver and system-wide CPU operations remain rejected.
- Reaper policy fixture distinguishes scoped affinity from privileged hardware writes.
- C11 tests cover operation admission and live apply/restore round trips on supported CI hosts.
- The desktop package smoke test performs a pinned run and verifies restoration.

## Run

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure -R 'processor-(control|affinity)'
```

The live affinity test changes only its own test thread and restores its original mask before exit. It does not provide evidence for clock, voltage, firmware, driver or device control.
