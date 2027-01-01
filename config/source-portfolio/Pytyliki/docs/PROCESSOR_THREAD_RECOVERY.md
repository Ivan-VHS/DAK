# Processor Thread Fault Recovery (PTFR) v1

## Purpose

PTFR adds a bounded event-correlation and recovery-planning layer to Pytyliki. It observes repeated fault records associated with an application worker, estimates their cadence, and returns a deterministic recovery recommendation. The event monitor uses caller-owned fixed storage and does not allocate or perform I/O.

PTFR does not repair a CPU core, cache cell, transistor, die, package, via or copper interconnect. It cannot clear a physical defect, undo electromigration or make an uncorrectable machine check recoverable. It changes application task behavior only where the task contract makes that recovery safe.

## Current implementation

| Component | Implementation | Boundary |
|---|---|---|
| Event monitor | `src/processor_thread_recovery.c` and `.h` | Fixed 16-stream table; 8 retained inter-arrival intervals per stream |\n| Windows RAS input | `src/ras_provider_windows.c` | Read-only WHEA Event Log snapshot; preserves record ID, timestamp, event ID and level; does not guess severity or worker attribution |\n| Non-Windows RAS input | `src/ras_provider_stub.c` | Explicit unsupported result until a platform provider is implemented |
| Cadence analysis | Median interval and maximum absolute deviation in parts per million | Requires a configurable minimum number of intervals; not a lifetime predictor |
| Recovery planner | Retry, redistribute, quarantine application worker, checkpoint-and-stop, safe-stop | Produces a plan; never applies host or kernel changes |
| Reaper policy | `automation/reaper/processor_thread_recovery.rpr` | Executable policy fixture for `RULE`, `ROOT`, `BOOT`, `START`, `SERVICES`, `SCENARIO` |
| Verification | `tests/test_processor_thread_recovery.c` and Reaper CI | Deterministic fixtures; not a live hardware probe |

## Worker event identity and cadence

A worker-fault series is keyed by \`(worker_id, fault_code, fault_kind)\`. Each application event records a monotonic timestamp and the logical CPU identifier supplied by the application runtime. The analyzer sorts a bounded local copy of the latest intervals, computes the median, then calculates:

\`jitter_ppm = max(abs(interval - median)) * 1,000,000 / median\`

A series is periodic only when its interval count reaches the configured minimum and its jitter is within the configured parts-per-million tolerance. Otherwise it is \`unknown\` or \`irregular\`. This is a recurrence indicator, not a statistical proof of root cause.

Default policy: four intervals (five observations), 100,000 ppm tolerance (10%), and one retry. Bounds are two to eight intervals, up to 500,000 ppm tolerance and at most three retries.

## Recovery policy

| Evidence | Recommendation | Preconditions |
|---|---|---|
| Transient application fault | \`retry_idempotent\` | Task explicitly declared idempotent; retry count bounded |
| Periodic transient fault | \`redistribute_task\` | Idempotent task and application-managed worker pool |
| Periodic corrected hardware report correlated to a worker | \`quarantine_application_worker\` | Correlation must be independently established; operator review |
| Watchdog recurrence | \`checkpoint_and_stop\` or \`safe_stop\` | A valid checkpoint must exist for checkpoint recovery |
| Uncorrected or fatal hardware error | \`safe_stop\` | Escalate to platform/OS recovery; preserve evidence |
| Insufficient or irregular evidence | \`observe\` | Do not infer a periodic defect from too few samples |

Every C recovery decision has \`applied = 0\`, \`host_cpu_state_change = 0\` and \`requires_privileged_adapter = 0\`. \`quarantine_application_worker\` means removing a worker from a Pytyliki-owned pool. It never means offlining a CPU or changing another process's scheduler affinity.

Retries must be idempotent. Redistribution is limited to the application's own pool. The operating system remains responsible for actual processor placement.

## Reaper command model

The Reaper source defines uppercase typed policy functions:

- \`RULE(...)\` constructs the bounded cadence/retry policy.
- \`ROOT(...)\` supplies a policy trust anchor and allowed application scope. It is not OS root privilege.
- \`BOOT(...)\` creates a validated \`ready\` state.
- \`START(...)\` transitions the policy to \`running\`.
- \`SERVICES()\` lists service contracts.
- \`SCENARIO(...)\` evaluates timestamps and task-safety flags.

The fixture values are synthetic. A Reaper VM pass validates policy behavior; it does not prove a live sensor or driver is present.

## Command-line use

The native CLI exposes the same bounded planner for caller-exported evidence:

```sh
pytyliki --thread-recovery path/to/processor-faults.csv
pytyliki --thread-recovery-demo
```

The CSV reader is deliberately offline and read-only. It accepts at most 4,096 records and 16 independent event series. Each row has six unquoted decimal/text fields:

```text
worker_id,timestamp_ns,cpu_id,fault_code,fault_kind,task_flags
7,1000000000,2,65,corrected_hardware,4
```

Supported fault kinds are `transient`, `corrected_hardware`, `uncorrected_hardware`, `watchdog` and `fatal`. The final bitmask is the OR of `IDEMPOTENT=1`, `CHECKPOINTED=2` and `MANAGED_POOL=4`. Timestamps must be monotonic within each worker/fault/kind series. The CLI rejects malformed rows, zero identifiers, overflow, inconsistent task flags and out-of-order timestamps.

The demo and checked-in CSV fixture are synthetic conformance inputs. An imported CSV does not become a hardware event merely because it uses a hardware fault-kind label; retain the exporting provider, original record identifier, machine identity, clock domain and attribution quality in the upstream evidence system. The current CLI reports the recovery plan only and cannot apply it to the host scheduler. `--ras-whea` is an independent read-only event-log viewer; it does not silently merge host records into worker attribution or feed the PTFR planner.

## Platform integration

See [PTFR platform adapters and evidence journal](PTFR_PLATFORM_ADAPTERS.md) for the current Windows WHEA-Logger, Linux EDAC, persisted RAS journal, reversible application-thread placement, Assembly, Rust, Swift and TypeScript status. The platform providers remain read-only. System-wide hardware events are never assigned to a PTFR worker without separate evidence.

## Validation

The native tests cover periodic and irregular worker-fault sequences, jitter, timestamp order, bounded capacities, recovery preconditions, SHA-256 known vectors, evidence-chain integrity/tamper detection, verified and rejected worker joins, and invalid affinity requests. Rust tests use a synthetic sysfs tree. Swift and TypeScript tests validate the consumer and digest layers. Windows CI compiles the WHEA adapter; Linux CI compiles the Rust adapter and Assembly helper.

Passing tests establish software behavior against the tested inputs only. They are not silicon certification, a guarantee of hardware recovery, a measurement of interconnect lifetime or a proof of live hardware availability.
