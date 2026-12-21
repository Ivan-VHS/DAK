# Duck — Reliability Standard v1

**Repository:** `Ivan-VHS/DAK`  
**Policy source:** `policy/specs/kernel/reliability.rpr`  
**Conformance suite:** `policy/tests/kernel_reliability_tests.rpr`  
**Native anchor:** `kernel/core/invariants.c`  
**Status:** reliability policy and host-testable native primitives; not a production-readiness declaration.

## Purpose and evidence rule

This standard maps the requested eight reliability areas to executable Reaper contracts, existing native DAK mechanisms and explicit qualification gates.

A Reaper result of `*-policy-only` means that a bounded decision rule has been evaluated. It does not mean that firmware, a device, a filesystem, a network interface, the scheduler or a privileged kernel path has enforced that decision. A host test proves only the tested function, revision, engine and inputs.

## 1. Boot, recovery and hardware

The existing `policy/specs/kernel/boot.rpr` defines an ordered boot phase contract. The new `hardware_profile_decision()` requires a named x86_64 BIOS/UEFI profile and explicit evidence for ACPI, interrupts, DMA, timers, power management and hot-plug. `boot_admission()` makes cold, warm, recovery and safe-mode decisions deterministic and refuses unverified images.

The native C invariant layer now provides a fixed-width crash record with canonical little-endian CRC-32 sealing and validation. It records CPU, fault reason, sequence, timer tick, instruction pointer, stack pointer and fault address. The CRC detects accidental corruption; it is not a signature or authentication mechanism.

**Not yet proven:** persistent panic-log storage, crash-dump capture from exception handlers, automatic boot-time selection wired to the bootloader, all motherboard/firmware variants, ACPI/PCI discovery, real DMA, timer calibration, sleep/wake or hot-plug. No BIOS/UEFI matrix is marked qualified without target run artifacts.

## 2. Memory, scheduling, IPC and fault containment

`memory_accounting_valid()` checks exact conservation of free, allocated and reserved bytes. `memory_window_stable()` validates a bounded, monotonic sample window and rejects memory or latency growth above caller-supplied limits. The existing C invariant layer checks allocator accounting, wait-for graph acyclicity and watchdog decisions; the existing scheduler and process code remain the implementation owners.

`service_failure_action()` requires crash evidence before restart, bounds restart attempts and separates critical-service recovery from noncritical-service isolation. `ipc_admission()` bounds queue depth and payload, checks deadlines and refuses a cyclic/unknown wait graph.

**Not yet proven:** a 24–72+ hour soak run, system-wide leak freedom, production deadlock/race absence, scheduler latency under target load, priority-inversion behavior, or end-to-end process/driver crash isolation. The sample-window policy is not a substitute for a long-running stress result.

## 3. Filesystem and storage integrity

`storage_commit_decision()` denies an invalid journal, full volume, missing data/metadata flush or failed readback. It admits only a fully evidenced transaction to the native commit boundary.

The repository also has `aur/`, a C11 A/B update transaction core. It validates bounded manifests, delegates signature verification, writes and verifies the inactive slot through explicit callbacks, persists `PREPARED` and `BOOT_PENDING` before arming the candidate, confirms only after boot health, and records bounded boot failures before restoring the previous slot. `aur/README.md` explicitly states that durability, WAL, inactive-slot IO and firmware boot-control semantics belong to trusted platform adapters.

**Not yet proven:** a production journaled/CoW filesystem, fsck implementation, power-loss crash matrix, durable flush semantics for every device, TRIM/discard under load or filesystem behavior at full capacity. The AUR state machine is implemented; production adapter durability and real-device rollback are not inferred from its callback tests.

## 4. Network and protocol resilience

`network_admission()` bounds packet size, retry count and RTT, and requires route, DNS and firewall evidence before policy admission. Existing network protocol contracts remain the canonical owners of packet and endpoint validation.

**Not yet proven:** NIC-backed data-plane throughput, loss/reordering recovery under real congestion, routing and DNS service integration, firewall enforcement, malicious-packet fuzzing on target hardware, or measured latency under saturation. Policy admission is not a packet capture or a successful network transfer.

## 5. Security and privilege boundaries

`privilege_admission()` validates the role and requested capability set, enforces role ceilings, requires a verified signature and NX evidence, denies writable-executable mappings and rejects debug backdoors in release builds. The rule is deny-by-default: a request must be present in the caller's granted capability set.

**Not yet proven:** end-to-end kernel enforcement of every role boundary, complete page-table W^X/NX enforcement across all mappings, ASLR coverage, cryptographic trust-root lifecycle, signed kernel/module deployment on physical machines or an audit proving that every release artifact is free from debug backdoors. C CRC-32 is not a substitute for signatures.

## 6. Driver ABI and lifecycle

`driver_admission()` requires a valid three-part ABI version, compatible major/minor contract, signature evidence, bounded buffers and DMA quiescence before unload. DABI64 and the existing driver descriptors remain versioned compatibility boundaries; this change does not alter their public layouts.

**Not yet proven:** loading/unloading every production driver, safe DMA teardown, buffer-edge behavior on hardware, sleep/wake and hot-plug regression coverage for each device, or compatibility across a published driver-version matrix. ABI policy admission is not proof that a driver backend exists.

## 7. Updates, recovery and operations

The existing AUR transaction core is the update mechanism of record, rather than a second updater. Its callbacks intentionally separate core state-machine logic from signature verification, durable transaction records, inactive-slot writes, slot readback, boot-control changes and restoration. A platform adapter must implement and test those operations before end-to-end A/B recovery is qualified.

The new `observability_sample_valid()` checks bounded CPU/RAM/I/O/network values and monotonic time. The repository's telemetry policy already covers saturating counters, bounded traces and cooperative quotas.

**Not yet proven:** end-to-end metrics collection, persistent structured logging, secure time synchronization, real recovery-image selection, power-loss-safe update callbacks, or an operator drill on a named hardware profile.

## 8. Release discipline

`release_gate()` refuses review eligibility when P0/P1 counts are nonzero or reproducible-build, signature, hash, test, documentation or support-plan evidence is absent. This is a policy gate; it does not scan issue trackers or independently prove a release.

A release claim must include the exact tag/commit, compiler and linker versions, build configuration, artifact hashes, signature verification, test commands/results, target profile, known limitations, security response channel and LTS/EOL policy. The presence of CI workflows alone is not evidence that every job passed.

**Not yet proven:** zero open P0/P1 defects, a bit-for-bit reproducible tagged release, complete vulnerability disposition, verified signing keys, a support-response SLA or an LTS/EOL commitment.

## Conformance map

| Area | Reaper / native mechanism | Evidence added or reused | Maturity |
|---|---|---|---|
| Boot and hardware | `hardware_profile_decision`, `boot_admission`, existing boot phase contract | New Reaper suite; existing boot contracts | Policy-only; hardware unqualified |
| Crash handling | `service_failure_action`; C crash-record seal/validation | C11 unit tests + Reaper fault policy | Host-testable record primitive; panic persistence not wired |
| Memory / scheduler / IPC | `memory_accounting_valid`, `memory_window_stable`, `ipc_admission`; existing C invariants | Reaper + C tests | Policy/host tests; long soak unrun |
| Storage | `storage_commit_decision`; existing AUR state machine | Reaper contract; AUR C tests | Update core implemented; filesystem and durable adapter qualification open |
| Network | `network_admission`; existing protocol policies | Reaper negative/positive fixtures | Policy-only; NIC load tests open |
| Security | `privilege_admission`; capability ledger and DABI64 contracts | Reaper negative fixtures; existing native contracts | Policy-only; full enforcement audit open |
| Drivers / ABI | `driver_admission`; existing DABI64 contracts | Reaper ABI fixtures | Policy-only; device lifecycle matrix open |
| Updates / operations | existing AUR transaction callbacks; `observability_sample_valid` | AUR tests + Reaper tests | Core and policy present; platform integration open |
| Release | `release_gate` | Reaper positive and negative fixtures | Policy-only; actual release evidence not supplied |

## Verification commands

From the repository root:

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --target dak_kernel_invariants_tests
ctest --test-dir build -R dak-kernel-invariants --output-on-failure
```

Reaper policy checks are executed by `.github/workflows/reaper-system-platform.yml` on the reference engine and VM:

```sh
PYTHONPATH=projects/reaper python -m reaper --check policy/specs/kernel/reliability.rpr
PYTHONPATH=projects/reaper python -m reaper --check policy/tests/kernel_reliability_tests.rpr
PYTHONPATH=projects/reaper python -m reaper policy/tests/kernel_reliability_tests.rpr
PYTHONPATH=projects/reaper python -m reaper --engine vm policy/tests/kernel_reliability_tests.rpr
```

A target qualification run must add the exact firmware, board/CPU, RAM map, bootloader, storage device, network adapter, driver versions, power-cycle procedure, start/end timestamps and raw result artifacts. A 24–72-hour stress run must include monotonic telemetry, memory/latency trends, restart count, kernel faults, I/O errors and a machine-readable exit result.

## Operational response / runbook

1. **Boot failure:** preserve serial/firmware output and the last valid crash record; do not overwrite the active slot while evidence is being collected. Select only a verified recovery image. If the previous image is not independently verified, stop and retain the disk image for analysis.
2. **Repeated service crash:** require a recorded crash sequence; apply a bounded restart policy; isolate noncritical services after the configured limit; route critical-service exhaustion to recovery.
3. **Memory or latency regression:** capture timestamped CPU/RAM/I/O/network samples, verify monotonic time and exact accounting, identify the first failing interval, then reproduce with the same workload before changing allocator policy.
4. **Storage error or power loss:** stop writes, preserve journal and transaction record, verify data and metadata readback, and use the AUR rollback path only through a qualified durable platform adapter.
5. **Network instability:** capture route/DNS/firewall state, packet and retry counters, RTT distribution and interface errors; keep packet sizes and retry budgets bounded.
6. **Driver fault or removal:** deny unload while DMA remains live; record driver ABI, buffer descriptors, device identity and outstanding leases before retry.
7. **Failed update:** inspect the persisted AUR phase and boot-attempt counter; restore the previous slot through the platform boot-control adapter and verify the restored image digest.
8. **Release block:** keep the candidate unpublished until P0/P1 counts, reproducibility, signatures, hashes, tests, docs and support plan are all evidenced.

## Current release statement

This change adds executable reliability policy and host-testable C contracts. It does **not** declare Duck production-ready, prove no P0/P1 defects exist, or claim physical-hardware, power-loss, network-load or 24–72-hour soak qualification. Those claims require the target evidence described above.
