# DAK Native System Services v1

**Status:** Reaper reference-runtime contracts implemented, including capsule migration and system restore-point policy; native privileged providers pending.  
**Language:** Reaper (`.rpr`) for all four system services and their shared audit policy.  
**Primary platform:** Intel/AMD x86-64. Elbrus remains a preserved compatibility track.  
**Scope:** Installer, driver runtime, package manager, update system, system restore-point/capsule migration policy and shared audit journal.

## 1. Architecture

The service modules are independent Reaper policy services. Each validates bounded input, returns a deterministic decision and exposes an explicit transaction or lifecycle state machine.

| Subsystem | Reaper module | Owns |
|---|---|---|
| Installer | `dak/system/installer.rpr` | Target admission, A/B + recovery layout validation, explicit consent and installation transaction policy |
| Driver runtime | `dak/drivers/runtime.rpr` | Driver metadata admission, publisher/signature state, device/ABI/architecture matching, least-authority lifecycle and safe-unload gates |
| Package manager | `dak/packages/manager.rpr` | Package manifest, version/ABI/architecture, dependency and payload-path validation, capability admission, removal policy |
| Update system | `dak/system/updates.rpr` | Signed-manifest state, version and sequence anti-rollback, inactive-slot choice, boot confirmation and rollback policy |
| Audit journal | `dak/system/audit.rpr` | Bounded, strictly sequenced append-only event-record and journal policy |

The modules reuse existing Reaper contracts for memory-range validation, architecture policy, capabilities, device descriptors and virtual-filesystem path components. They do not duplicate the kernel or storage implementation.

## 2. Common trust and effect boundary

- An external manifest or payload starts untrusted.
- The string state `verified` is an input from a future trusted signature-verification provider; the Reaper policy module does not verify cryptography itself.
- Installer source, driver and package descriptors carry publisher identity and a content digest in addition to signature state. A trusted provider must authenticate the attestation that sets `verified`.
- A digest proves byte identity only. Publisher authenticity requires a signature verified against an explicitly trusted key.
- `revoked` is a hard rejection state. Missing, malformed or unknown trust states fail closed.
- The current modules return `*-plan-only` decisions. They never write disks, extract archives, execute packages, map driver payloads, enable IRQs, touch MMIO/DMA, edit firmware or switch boot slots.
- No operation has ambient authority. A future provider must authenticate the caller and enforce narrow capabilities again at the privileged boundary; a Reaper policy result alone is not authorization.
- Destructive installation needs explicit consent, a verified source and a ready recovery path. Commit additionally requires a verified boot result.

## 3. Installer contract

### Input records

Target: `[disk_id, architecture, disk_bytes, logical_sector_bytes, firmware_mode, consent]`.

Source evidence: `[publisher, digest, signature_state]`.

Partition: `[partition_id, kind, start_byte, length_bytes]`, where kind is `efi`, `bios_boot`, `system`, `recovery` or `userdata`.

A valid layout is sorted by start byte, starts after the first 1 MiB of disk metadata, contains exactly one `system_a` and one `system_b` partition, exactly one recovery partition and at most one user-data partition. The EFI or BIOS boot partition starts at the 1 MiB boundary. Partition IDs are unique. UEFI requires exactly one EFI partition and no BIOS boot partition; BIOS requires exactly one BIOS boot partition and no EFI partition. Every partition start and length is 4 KiB aligned, in bounds and non-overlapping.

### API

- `target_valid(target) -> bool`
- `source_record_valid(source) -> bool`
- `admission(target, source, recovery_state, partitions) -> decision`
- `partition_valid(partition, disk_bytes) -> bool`
- `layout_valid(partitions, disk_bytes, firmware_mode) -> bool`
- `transition_valid(current, next) -> bool`
- `commit_policy(state, consent, source, recovery_state, boot_state) -> decision`

Transaction path: `planned → validated → staged → ready_to_commit → committed`. Failure and rollback are explicit; skipping a phase is rejected.

## 4. Driver runtime contract

Driver descriptor: `[id, abi, bus, architecture, capabilities, publisher, digest, signature_state, payload_bytes]`. Device descriptors reuse the existing six-field DAK Driver Core resource record. Resource admission is mandatory inside driver admission and rejects conflicts with already registered device ranges or exclusive IRQ ownership.

Admission requires a verified, non-revoked signature state, a non-empty publisher, matching architecture and bus, a supported ABI and a capability set contained by the grants. Payload size is bounded to 256 MiB.

Lifecycle path: `candidate → verified → admitted → mapped → initialized → running`. The current module models these states only. It does not map memory or start a module.

Unload requires a running/stopping driver and affirmative evidence that IRQs are quiesced, DMA is stopped and the device is quiesced.

### API

- `descriptor_valid(driver) -> bool`
- `resource_admission(device, registered_devices) -> decision`
- `admission(driver, device, registered_devices, target_arch, expected_abi, supported_buses, grants) -> decision`
- `transition_valid(current, next) -> bool`
- `unload_policy(state, irqs_quiesced, dma_stopped, device_quiesced) -> decision`

## 5. Package manager contract

Package record: `[id, major, minor, patch, architecture, abi, kind, dependencies, requested_capabilities, digest, publisher, signature_state, payload_bytes]`.

Supported kinds are application, system, driver and library. Payloads are bounded to 2 GiB. Every payload path is passed as normalized path components. Package admission itself requires these paths and rejects the package when the shared VFS contract finds empty, dot, parent, embedded slash or embedded backslash components. All dependencies must be present before staging; requested capabilities must be a subset of the package manager's explicit grants.

Transaction path: `planned → verified → resolved → staged → committed`, with rollback from verified/resolved/staged states. Protected system packages and packages with dependents cannot be removed by the plan.

### API

- `package_valid(package) -> bool`
- `dependencies_satisfied(required, installed_ids) -> bool`
- `paths_valid(paths) -> bool`
- `admission(package, payload_paths, target_arch, expected_abi, installed_ids, grants) -> decision`
- `transition_valid(current, next) -> bool`
- `remove_policy(state, dependent_count, protected) -> decision`

## 6. Audit journal contract

Audit record: `[sequence, request_id, actor, action, resource, outcome, reason, previous_digest, digest]`. Records are strictly sequenced from 1, link each event to the prior digest (the first record links to `genesis`), and are bounded by the caller's configured maximum. Append intent is rejected for gaps, malformed entries, invalid prior history, broken digest links or capacity exhaustion.

### API

- `record_valid(record) -> bool`
- `chain_valid(records) -> bool`
- `append_policy(records, record, max_records) -> decision`

This Reaper module validates append intent and digest-link ordering only. It does not recompute or authenticate digests. Durable append-only storage, tamper-evident hashing/signing, access control and retention policy belong to the trusted storage/security provider.

## 7. Update system contract

Update manifest: `[channel, major, minor, patch, architecture, sequence, payload_bytes, digest, publisher, signature_state]`.

Admission requires a verified non-revoked signature state, valid digest and publisher fields, matching architecture, a sequence strictly above the installed sequence, and a semantic version strictly newer than the installed version. The target slot is always the inactive member of A/B.

Transaction path: `idle → verified → staged → armed → boot_pending → confirmed`. Failed boot confirmation may enter `rolling_back → rolled_back`. Healthy boot evidence is required before confirmation; pending health never commits.

### API

- `manifest_valid(manifest) -> bool`
- `version_newer(candidate, current) -> bool`
- `admission(manifest, target_arch, current_version, current_sequence) -> decision`
- `inactive_slot(active_slot) -> slot`
- `activation_policy(active_slot, target_slot, payload_state, boot_entry_state) -> decision`
- `transition_valid(current, next) -> bool`
- `boot_result_policy(health, attempts, max_attempts) -> decision`

## 8. Capsule migration and system restore points

The dedicated policy contracts are documented in [DAK_RESTORE_POINTS_V1.md](DAK_RESTORE_POINTS_V1.md):

- `dak/system/capsule_migration.rpr` validates a signed capsule, target OS/architecture and source generation, then requires a linked system restore point before stage/commit.
- `dak/system/restore_points.rpr` validates a durable read-back descriptor, preflights space/consent/capabilities and controls exact-generation restore.
- The mandatory order is capsule verification → restore-point creation and read-back verification → staging → atomic commit gate → boot-health confirmation; failed boot requires the linked restore point.
- These are Reaper policy decisions only. The native Pytyliki/kernel storage provider, actual snapshot writes, flush/read-back, boot control and recovery execution remain pending.
- Illidia's existing session snapshots do not satisfy the system restore-point requirement.

## 9. Verification matrix

The DAK Reaper contract workflow must validate every `.rpr` file under `dak/`, then execute `contract_tests.rpr` under both the tree-walk engine and VM.

Audit coverage includes malformed request identities, non-consecutive sequences, broken prior-digest links and append-capacity exhaustion. Package-path coverage includes embedded POSIX and Windows separators inside components. Required negative coverage includes: missing consent, unverified/revoked provenance, missing recovery, malformed and overlapping partitions, driver bus/architecture/ABI/capability/resource mismatch, active DMA/IRQ during unload, missing dependencies, path traversal, protected package removal, version and sequence rollback, invalid A/B slot, skipped state transitions and unhealthy boot confirmation.

## 10. Native implementation gates

These Reaper contracts are not a disk installer, package extractor, driver loader or updater. A privileged implementation must not be marked delivered until the following independent gates exist and pass:

1. Cryptographic verifier with trusted-key provisioning, revocation and authenticated provenance results.
2. Kernel-enforced DABI64 syscall provider and per-operation capability checks.
3. Reusable memory manager, address spaces, process isolation, interrupt and DMA/IOMMU ownership.
4. Native storage/filesystem implementation with crash-safe writes, fsync/barrier semantics and atomic transaction metadata.
5. Installer image verification, safe disk discovery, explicit device identity confirmation, write ordering, interruption recovery and tested rollback.
6. Driver discovery and compatibility database, signed module format, isolated mapping, IRQ/DMA lifetime and safe unload.
7. Package archive parser with bounded extraction, canonical path checks, dependency solver, atomic database and uninstall ownership.
8. A/B update boot integration with boot-success confirmation, anti-rollback persistence, recovery image and power-loss testing.
9. QEMU BIOS/UEFI tests, hardware qualification on supported Intel/AMD x86-64 systems, and separate Elbrus build/boot evidence.
10. Bounded audit-journal storage with tamper-evident event authentication, retention and recovery tests.
11. Full tree-walk/VM/native conformance, resource-limit, malformed-input, corruption, power-loss and rollback tests.

Until then, the four system-service modules and shared audit policy remain policy-only and return plan-only decisions. This boundary is intentional and security-critical.

## AETHER-PULSE v1 — user-session companion, not a privileged system service

AETHER-PULSE is specified separately in [AETHER-PULSE v1](AETHER_PULSE_ARCHITECTURE_V1.md). It is a visible, opt-in per-user desktop/mobile performance observer and recommendation engine. It is deliberately **not** registered as a kernel service, privileged daemon, device driver or ambient sensor process.

- The canonical profile defaults collection and cross-device sync to disabled.
- Reaper policy accepts normalized aggregate resource-pressure values only; it has no hardware, process, socket or scheduler effects.
- Windows execution is a user-session companion; Android continuous monitoring, when explicitly enabled, must be an ordinary foreground service with a persistent notification and the platform-required permissions.
- Any cross-device sharing reuses the existing RMSP v1 authenticated peer and consent path. It does not bypass Global Hive admission or use state-mutating QUIC 0-RTT.
- The only candidate automatic adjustment is lowering priority for an AETHER-PULSE-owned worker after the user enables it. Changes to global policy or another process are prohibited.

The product label `1.0.0-FINAL` is reserved as a requested release target. This architecture change does not ship a desktop/mobile executable, privileged provider, sensor collector or signed release.


## dak.seamvault.v1 — local commitment ledger, specified provider boundary

Seamvault is an application-owned contract and journal, not a general system task scheduler. The browser prototype uses a namespaced local profile record and user-selected `.svl` capsule files. Reaper modules specify the domain invariants and pure ledger transitions. The DAK service ID is registered in the base package design catalogue, but there is no native service provider or kernel capability implementation in this change.

### Contract boundary

- Pact state is `draft → sealed → fulfilled`, or `void` after `current_tick > deadline_tick`. Sealing makes pact conditions immutable for the domain API.
- Adjudication rejects unsealed or expired pacts. Fulfillment requires a bounded, non-empty evidence note and yields a typed `PactResult`.
- The ledger accepts at most one result per pact, validates result-to-pact identity/weight, and records an ordered event history.
- A causal dependency may reference only an earlier sealed pact. This insertion rule produces an acyclic graph without trusting an unbounded external graph traversal.
- Ledger seed, tick and ordered entries determine the same report for the same event sequence. No wall-clock scheduling is implied by logical ticks.
- Capsule import/export is manual. The digest is SHA-256 over a canonical payload and protects integrity only; there is no publisher signature, trusted-key or author authentication contract.
- The current Mora prototype is local to one browser profile. It does not implement RMSP/peer sync, cloud sync, notifications, background jobs, process launch, filesystem-wide access or kernel scheduling.

### API and integration status

The design registration `dak.seamvault.v1` is a proposed application service boundary. The current implementation surface is a Reaper policy package plus a browser user-space panel. A future native provider must use the DAK storage transaction contract: append and flush the WAL entry before publishing a new state/index or emitting any sync delta. It must also version durable recovery semantics, VFS capability checks, event retention, conflict policy and authenticated capsule provenance before it can be marked implemented. Until those gates pass, native service status remains **specified**, not implemented.
