# Duck Failure Pre-emption and Containment Guard v1

**Status:** native C11 policy core and host regression tests are implemented. The x86-64 Stage 1 boot path reports boot failures and CPU exceptions through the guard. The UEFI loader, full runtime service manager, production storage stack, hardware drivers and persistent crash store are not thereby made complete.

## Purpose

Duck receives failure signals from several unrelated operating-system families. A hexadecimal value is not meaningful without its namespace: `0x0000000A` as a Windows bugcheck is not POSIX `EACCES`, and a `0xC000...` NTSTATUS is not a Linux errno. A list of names alone cannot safely determine a repair.

Each observation is normalized into a code namespace, owning source, failure domain, severity, raw code, stable subject ID, monotonic timestamp and explicitly measured warning flags. The raw source code is preserved unchanged. Numeric codes are never compared across namespaces.

Namespaces include Windows bugcheck, HRESULT, NTSTATUS and Setup; POSIX errno and signal; Linux/macOS/BSD kernel; firmware; network protocol; HTTP; runtime; and Duck-native diagnostics.

## Pre-emption inputs

`dak_fault_guard_evaluate` accepts early-warning samples before an error has occurred. These are measured conditions, not predictions inferred from an error message.

| Signal | Protective recommendation |
|---|---|
| Low / critical memory reserve | Reclaim clean cache, throttle background work, stop noncritical bursts at critical pressure |
| CPU saturation | Throttle background work |
| I/O saturation / queue near limit | Apply backpressure and protect interactive I/O |
| Thermal margin shrinking | Thermal throttle and reduce background work |
| Storage media degradation | Backpressure and stop noncritical write load |
| Filesystem integrity warning | Stop new writes, request read-only mode, preserve evidence, require operator review |
| Repeated device timeouts | Switch to a fallback backend before retrying the device |
| Network link flapping | Bounded network backoff and preserve a local queue |
| Untrusted wall clock | Defer wall-clock-dependent work; use a trusted monotonic source where available |
| Certificate nearing expiry | Notify; never bypass certificate validation |
| Low battery | Reduce background work and select a low-power policy |

The existing `foundation/resource_governor.c` remains the owner of continuous CPU, memory, I/O, thermal and battery thresholds. The fault guard consumes normalized warning flags and decides a conservative response; it does not duplicate sensor sampling.

## Containment and recovery policy

| Source / domain | Default response |
|---|---|
| Kernel fatal exception | Preserve diagnostic evidence, record vector/code and halt; do not retry a compromised kernel context |
| Boot / firmware | Use rollback only when an alternate boot target has already been validated; otherwise capture diagnostics and halt |
| Storage / filesystem | Stop new writes and apply I/O backpressure; critical filesystem/integrity faults request read-only mode and operator review |
| Memory pressure | Reclaim clean cache, throttle work and contain noncritical activity |
| Driver / GPU / audio / input | Fall back first; bounded retry only for declared-recoverable faults; repeated failures disable and quarantine that device path |
| Network | Back off and preserve local queued work; do not weaken TLS, DNSSEC or certificate checks |
| Service / application / package / runtime | Bounded exponential backoff; a repeated crash loop is quarantined and requires a fresh recovery plan |
| Security / trust / signature / attestation | Deny the affected operation, quarantine the source and require operator review; never auto-disable security controls |
| Unknown category | Preserve the raw code and evidence, deny the unknown operation and require classification; no optimistic retry |

The guard returns action bits. It does not itself reset hardware, remount filesystems, restore data, start processes, alter firmware, change Secure Boot, bypass signatures, delete files or run repair utilities. The owning manager must verify its capability, provider availability, object generation and rollback safety before carrying out an action.

## Repeat and crash-loop protection

The policy retains a fixed-size, caller-owned history of 32 observations. Repeat counting is scoped to the same source, domain and subject ID inside a caller-configured monotonic window. The history never allocates memory.

Recoverable service/device failures receive capped exponential cooldown recommendations. Once the repeat threshold is reached, the service is quarantined or the failing device path is disabled and a fallback is required; the policy no longer recommends an immediate restart. Storage and security faults never enter a generic restart loop.

The caller must supply monotonic ticks. A regressing clock is rejected. The policy does not assume that ticks are milliseconds; the manager owns tick conversion and timer delivery. A guard instance is single-writer, so managers must serialize concurrent updates. The early boot panic path keeps CPU-exception reporting out of the general event-journal append path.

## Boot integration

The BIOS/Limine Stage 1 kernel links the freestanding `foundation/fault_guard.c` policy core. Boot-stage fatal errors and CPU exception dispatch use the same normalized fault record and print the resulting action mask to the serial diagnostic stream. CPU exceptions still halt; the guard does not attempt to resume an unsafe kernel context.

The early boot event journal remains a bounded in-memory journal, not persistent storage. Therefore a power loss can still remove the recorded history. A persistent panic record and reboot-time crash viewer require a durable storage provider and are separate release gates.

## Mapping the supplied catalogue

The supplied Windows bugcheck values (`0x00000001` through the `0x00000154` family), Win32/HRESULT values (`0x8007...`), servicing HRESULTs (`0x800F...`), NTSTATUS values (`0xC000...`), setup codes (`0xC190...`), POSIX errno/signals, Linux kernel messages, firmware/ACPI/UEFI failures, storage/filesystem errors, network/TLS/HTTP errors, GPU/audio/input failures, service/package-manager failures, and application/runtime/VM errors fit the namespaces and domains above.

This v1 does not pretend every string in the supplied catalogue is an independently implemented repair. Many entries are symptoms, event IDs, protocol states, hardware telemetry or errors belonging to another OS. Their producer must first report the correct namespace, source, domain, severity and recoverability. The guard then applies one consistent policy without confusing identical numeric codes.

## Build and test

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Focused native tests cover early warnings, capped backoff, repeated service quarantine, filesystem read-only containment, security fail-closed behavior, device fallback, validated boot rollback, unknown codes and monotonic-time regression.

## Production integration gates

1. Feed real resource and device-health telemetry into the warning flags.
2. Bind action bits to capability-checked service, driver, network and storage managers.
3. Persist crash evidence with a durable journal and verify power-loss recovery.
4. Add hardware/QEMU fault injection for PCI, NVMe/SATA, USB/HID, GPU/audio, network and firmware paths.
5. Qualify recovery on each supported device and boot target before marking a repair automatic.

Until those providers and tests exist, the corresponding action is a policy recommendation, not a claim that Duck can already repair every listed hardware or firmware fault.
