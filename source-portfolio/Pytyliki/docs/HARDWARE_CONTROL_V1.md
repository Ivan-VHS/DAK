# Hardware Control v1

**Maturity:** implemented for scoped CPU-thread placement on Windows and Linux.  
**Runtime:** native C11 adapter, invoked through the focused Workbench CLI.

## What the control does

Pytyliki can optionally constrain the benchmark CLI's calling thread to one logical processor already present in that thread's effective operating-system affinity set. It does not move unrelated processes or threads and does not widen permissions granted by the OS.

The adapter follows a reversible lease:

1. Query the calling thread's processor group and permitted logical processors.
2. Validate the selected group/CPU against that snapshot.
3. Save the exact previous affinity in a caller-owned lease.
4. Apply a single-CPU affinity to the calling thread.
5. Run the bounded warm-up and measurement passes on that thread.
6. Restore the previous affinity on the same thread before publishing a successful report.

If the target is not allowed, the platform is unsupported, or the OS refuses the change, the operation fails closed. A restoration failure makes the suite fail instead of claiming success. If the process terminates unexpectedly, the operating system destroys the thread and its thread-local affinity state.

## CLI

Inventory the current thread's permitted CPUs:

```sh
pytyliki-workbench-cli --profile --json
```

The profile includes `thread_affinity.processor_group_count`, `thread_affinity.current_group` and `thread_affinity.allowed_processors`.

Pin a bounded suite to a CPU selected from that list:

```sh
pytyliki-workbench-cli --suite --repeat 3 --affinity-group <current_group> --affinity-cpu <allowed_processor> --json
```

The suite result includes `thread_affinity.requested`, `applied`, the selected group and logical processor, `restored`, and the scope. When no affinity flag is supplied, the benchmark uses the operating system's default thread placement.

## Desktop Workbench

Use **Inspect processor** to populate the CPU selector. Enable **Pin benchmark thread**, choose one of the displayed OS-permitted CPUs, and confirm the prompt before starting the suite. The setting is active only inside the native benchmark child process and is restored before the report is returned to the UI.

## Platform behavior

- **Windows:** uses processor groups and `GetThreadGroupAffinity` / `SetThreadGroupAffinity`. The selector shows the current thread's permitted processors in its current group.
- **Linux:** uses `pthread_getaffinity_np` / `pthread_setaffinity_np` and respects cpuset/container restrictions. The reported group is zero because Linux affinity is represented as one CPU set by this adapter.
- **Other platforms:** the capability query and control fail closed; no emulation or fake success is reported.

## Deliberate limits

This release does not alter CPU frequency, turbo/boost state, voltage, power limits, fan curves, GPU clocks, memory timings, BIOS/UEFI, firmware, microcode, MSRs, I/O ports, physical MMIO, DMA, interrupt routing, drivers, global scheduler policy or system-wide CPU online state. Those controls require separate hardware-specific adapters, privilege boundaries, explicit risk acknowledgement, telemetry validation and rollback.

A successful affinity request confirms that the OS accepted a thread-level scheduling constraint. It does not guarantee a clock frequency, exclusive core ownership, thermal headroom or a faster benchmark result.

## Verification

CTest targets:
- `processor-control-c11-tests` — explicit/bounded operation-admission policy.
- `processor-affinity-live-roundtrip` — query, preview, apply, single-CPU narrowing, same-thread restore and exact-set comparison.

The desktop package smoke test also chooses the first CPU from the profile's allowed set, runs a one-repeat pinned suite and verifies the report says restoration succeeded.
