# DAK Sovereign 2027 — Architecture Integration Standard

**Version:** 1.0  
**Status:** Architecture baseline and staged implementation plan  
**Owner:** DAK  
**Date:** 2026-12-28  
**Applies to:** `Ivan-VHS/DAK`

> This document consolidates the supplied Sovereign Edition design into the existing DAK architecture. It is not a declaration that every subsystem is implemented or release-ready.

## 1. Product identity and architectural law

The operating system is named **DAK**. Use **DAK OS** when the full product category is useful. The canonical desktop and session shell is **Mora**. **DAKBoot** is the first-party boot and handoff component. **Reaper** is the programming language and policy/toolchain owner; it is not the operating system. **Pytyliki** supplies qualified native mechanisms where its adapter contract is verified.

The product is one coherent OS with explicit execution and trust boundaries:

```text
Firmware / DAKBoot
        |
Validated boot handoff + product identity
        |
DAK kernel (freestanding native core)
        |
DABI64 / capabilities / device contracts
        |
System services (IPC, storage, network, device lifecycle)
        |
Mora (single desktop, session and application centre)
        |
First-party applications and separately owned workbenches
```

A modular monolith means one product composition graph, not one privilege domain. Kernel, user space, host tools, drivers and compatibility processes remain isolated. Mora does not reimplement kernel mechanisms. An application request is not authority: the capability broker decides whether the operation is permitted, and a native provider must supply evidence that the operation actually completed.

### Naming rule

- Product and user-visible OS identity: `DAK`.
- Desktop/session shell: `Mora`.
- First-party bootloader: `DAKBoot`.
- Compatibility/launch boundary: `DAKBridge`.
- New source, service, package and CLI names use the DAK naming family.
- Historical ABI names, serialized v1 identifiers, old state directories and separately named products are not blindly rewritten. Migrate them only through a versioned contract, forwarding compatibility and upgrade/rollback tests.

The existing product-identity contract in `foundation/product_identity.h` and `foundation/product_identity.c` remains authoritative. This document does not create a second identity mechanism.

## 2. Design principles

1. **Enforce at the narrowest trusted boundary.** Policy describes intent; the kernel or qualified native provider enforces it.
2. **Default deny.** Missing, stale, malformed, ambiguous or unverifiable authority is denied.
3. **Bound every input and operation.** Sizes, counts, offsets, timeouts, retries, queue depth, CPU budgets and memory are explicit.
4. **Make state transitions recoverable.** Durable state is committed before it is published; interrupted work is replayed or quarantined deterministically.
5. **Keep real-time paths allocation-free.** No filesystem, network, blocking lock or unbounded logging in hard interrupt or real-time callback paths.
6. **Make degradation safe, not punitive.** Contain faults and protect unrelated work; do not punish a process or disable security controls to preserve an arbitrary performance target.
7. **Separate simulation from execution.** A host model, browser preview, policy test or in-process simulation is not proof of kernel or hardware behavior.
8. **Promote by evidence.** A capability advances from specified to implemented only when its native path, negative tests and target-specific evidence exist.

## 3. Integration of the twelve Sovereign blocks

The following matrix maps the supplied concepts to the current DAK architecture. The implementation status is intentionally conservative.

| Block | DAK integration point | Engineering decision and current boundary |
|---|---|---|
| **NSS — Neural-Sovereign Shield** | `DAK/security/capability_broker.rpr`, `DAK/security/capabilities.rpr`, `docs/DAK_GPU_FAULT_GUARD_V1.md` | Build an explicit accelerator-use capability and a signed, versioned model/action pact at the driver boundary. Reaper may validate policy inputs; signature verification and device enforcement belong to a trusted native provider. Do not assume a universal “ring -1” hook or intercept every vendor NPU/GPU API. The current broker is default-deny policy; a complete NPU pact verifier is not claimed. |
| **TFS-Ω — Temporal Filesystem Snapshot** | `DAK/storage/journal.rpr`, `docs/DAK_RECOVERY_POINT_V1.md`, `docs/DAK_EVENT_JOURNAL_V1.md` | Treat the append journal and recovery-point policy as foundations, not as a finished filesystem. Commit payload, durable prepare record and durable commit marker in order; publish only after verified durability. A root-pointer switch may be constant-time, but locating, replaying, materializing and compacting data are storage-size-dependent. The event journal is an in-memory diagnostic buffer, not persistent snapshot storage. |
| **MPG — Molecular Power Governor** | `docs/DAK_AETHER2X_POWER_SUBSYSTEM_V1.md`, `kernel/power`, processor-control provider | Reuse the existing AETHER-2X policy and capability-gated power-profile path. Native policy evaluation is implemented; live telemetry and qualified hardware adapters remain separate maturity gates. No generic raw MSR, PMIC, voltage, fan or firmware writes. Replace the claimed 65% gain and precise battery-runtime promises with benchmarked per-device measurements. |
| **SUIF — Sovereign UI Fabric** | Mora shell, `docs/DAK_MORA_SHELL_CONSOLIDATED_V1.md`, existing Mora design contracts | Mora is the one desktop/session shell; do not add a competing UI framework solely to realize the SUIF name. Use transactional state, capability-backed actions, bounded event delivery and honest loading/denied/error states. Measure event-to-visible-frame latency on declared hardware; do not promise a universal 2 ms bound or a fixed 1 ms animation tick without measurements. |
| **CRI — Cryptographic Repository Integration** | `DAK/manifest.py`, package and distribution contracts, `federation/repositories.v4.json`, product identity | Reuse the existing manifest, package and repository-federation graph. Require canonical serialization, content digests, signed release roots, provenance, anti-rollback metadata and verified upgrade/rollback. Do not claim that every file read is already authenticated or that a P2P network removes the need for trust roots. Transport (central or peer-to-peer) is independent from authenticity. |
| **ZPS — Zanosa Penalty System** | `docs/DAK_GPU_FAULT_GUARD_V1.md`, service recovery and resource-governor contracts | Replace punitive “penalties” with deterministic fault containment: classify, quiesce, cap, degrade optional work, recover or fail closed. Preserve evidence and allow bounded retry. GPU Fault Guard already describes a serialized, capability-gated recovery state machine; general cross-service enforcement remains a separate integration task. Never kill a service solely for a noisy metric. |
| **OCSL — Offline-Cloud Simulation Layer** | DAK IPC, shared-memory and network service contracts | Provide an explicitly selected local-service simulation profile for offline development. Shared-memory calls are not semantically identical to TCP/UDP/QUIC/TLS. Keep local IPC tests separate from wire-protocol conformance, timeout, reconnect, authentication and packet-boundary tests. No transparent substitution of a local stub for a remote production dependency. |
| **AOC — Auditable Observability Core** | `docs/DAK_EVENT_JOURNAL_V1.md`, `foundation/event_journal.h`, `foundation/event_journal.c` | Extend the bounded event journal through explicit producer adapters and stable event IDs. The current journal is fixed-capacity, in-memory and not connected to all kernel producers; it is not a persistent columnar database and does not provide zero-overhead tracing. Count dropped events, bound payloads, and define per-CPU ordering before interrupt-context producers are added. |
| **HIDV — Hardware Inventory & Driver Verification** | `DAK/hardware_inventory.py`, device/driver ABI contracts, `docs/DAK_HOST_HARDWARE_V2.md` | Inventory hardware and validate driver ABI, provenance, signature and resource declarations before binding. Isolate an unsupported optional device rather than forcing the whole machine into Safe Mode; reserve system-wide recovery for a genuinely boot-critical dependency. Hardware fingerprints must be privacy-preserving and local by default. |
| **RAVP — Realtime Audio/Video Pipeline** | DAK graphics, device and clock contracts; external application boundaries | Keep DAK responsible for generic device access, scheduling and graphics boundaries—not a new embedded DSP/audio-engine stack. Audio/DSP product ownership remains with VentuSample. Video/HDR features require a real decoder, compositor and display-provider path with format and metadata tests. Do not claim sub-frame or lossless HDR behavior from a policy or UI mock. |
| **SDB — Secure Digital Boundaries** | `DAK/security/capabilities.rpr`, `DAK/security/capability_broker.rpr`, `docs/DEFENSIVE_SECURITY_DOCTRINE.md` | Use per-resource, per-operation grants; explicit foreground consent for sensitive access; visible camera/microphone/location indicators; revocation and audit. Encrypted vaults, unlinkable identities and messaging protocols need their own threat models, key lifecycle, recovery and interoperability tests. Do not describe biometric gating or foreground-only access as physically enforced until the native provider proves it. |
| **BSHT — Bootstrap Self-Hosting Toolchain** | Root CMake/build graph, DAKBoot, compiler/toolchain contracts | Deliver reproducible stages with pinned inputs, independent rebuilds, binary comparison, provenance and an offline bootstrap path. The existing UEFI DAKBoot path is not the same as a complete self-hosting compiler/linker toolchain. A bootstrap chain improves auditability; it does not by itself prove the absence of backdoors. |

## 4. Corrected technical contracts

### 4.1 Accelerator authorization

A request to use an accelerator must identify the caller, device, operation, model digest, memory bounds and requested lifetime. The capability broker checks the principal/resource/operation tuple. A native driver adapter validates the signed pact and device-specific limits before queue submission. The driver must reject stale grants, changed model digests, unsupported operation bits, integer overflow, out-of-range buffers and revoked sessions.

The policy layer must never accept a caller-supplied boolean such as `signature_valid=true` as cryptographic evidence. Signature verification must occur inside a trusted provider using a key bound to the active trust store. No tensor contents need to be copied for a metadata-only authorization decision, but the provider must still validate that referenced buffers belong to the authorized address space and device mapping.

### 4.2 Storage commit and recovery

The journal must define a versioned record header, monotonic sequence, transaction identity, payload digest, record kind, checksum/integrity field and commit state. The storage provider owns the actual flush/FUA/barrier semantics. Recovery accepts only complete, validated committed transactions; torn tails are ignored or quarantined, never promoted to success.

A snapshot catalogue must distinguish:
- creating a recovery point;
- committing payload and metadata durably;
- publishing the committed point;
- switching the active root;
- replaying or materializing a point;
- retention and compaction.

These are separate operations with separate complexity and failure guarantees. An O(1) root reference update does not mean arbitrary snapshot restoration or full-disk reconstruction is O(1).

### 4.3 Power and performance policy

MPG consumes typed telemetry with source identity, monotonic sample time, validity mask and explicit unit definitions. It rejects stale, future-dated, duplicate and out-of-order samples. Policy uses hysteresis and dwell times to prevent oscillation. Applying a profile requires an explicit processor capability and a qualified platform callback.

Energy savings, frame latency, thermal ceilings and battery-runtime estimates are measured outputs—not constants in a manifesto. Every benchmark records hardware model, firmware, driver, thermal state, workload, baseline, sample count and variance. When a value is unavailable, the UI must say so instead of estimating precision it does not possess.

### 4.4 Observability and recovery

Each event has a stable subsystem ID, event ID, severity, monotonic timestamp, boot/session epoch and bounded payload. Sequence ordering is defined per producer; global ordering must not be inferred from unsynchronized CPU-local counters. Full buffers increment a dropped-event counter and preserve earlier evidence.

Recovery policy runs in a serialized supervisor context. Hard interrupt and real-time paths only capture bounded facts and enqueue work. Recovery may reset a queue, rebuild a context, invalidate stale handles or restart a user-space service; it must not silently change security grants or erase failure evidence.

### 4.5 Cryptographic agility

Cryptographic algorithm names and wire identifiers are versioned data, not informal labels. The policy must support algorithm agility and an explicit migration window. As of this document's review date, NIST's finalized post-quantum standards include ML-KEM (FIPS 203) for key establishment and ML-DSA (FIPS 204) plus SLH-DSA (FIPS 205) for signatures. FN-DSA, derived from Falcon, is still in NIST's FIPS 206 standardization work and must not be represented as a finalized FIPS standard until NIST publishes it. See the [NIST PQC standards overview](https://csrc.nist.gov/Projects/Post-Quantum-Cryptography) and [NIST IR 8547, October 2026](https://csrc.nist.gov/pubs/ir/8547/final).

A DAK implementation must select parameter sets, encodings, key storage, revocation, certificate/manifest binding and crypto-provider lifecycle through a versioned contract. It must not invent its own cryptographic primitives or treat a hash as a signature.

## 5. Implementation sequence

Each vertical slice must land code, negative tests, integration and evidence together. Do not create parallel versions of existing subsystems.

| Slice | Deliverable | Completion gate |
|---|---|---|
| **S0 — Identity and architecture** | Canonical DAK names in architecture and primary entry surfaces; retain ABI compatibility paths | Product identity CTest, repository naming audit, documentation links and regression tests |
| **S1 — Boot trust boundary** | DAKBoot handoff, boot-info validation and DAK product identity in the same boot path | Host parser tests, image build, BIOS/UEFI QEMU evidence for the declared profiles |
| **S2 — Capability and device authority** | Capability grants tied to principal, device, operation, lifetime and revocation | Deny-by-default, malformed input, stale/revoked grant and device-boundary tests |
| **S3 — Storage integrity** | Versioned journal records and native durable provider behind existing storage boundary | Crash injection at every write/flush/commit boundary; torn-tail, replay and rollback tests |
| **S4 — Power and fault containment** | AETHER-2X provider integration and shared fault/recovery reporting | Simulated policy tests plus hardware-qualified adapter tests; no unqualified register writes |
| **S5 — Mora system integration** | Shell actions, device/security indicators and system diagnostics sourced from real capabilities/events | End-to-end session tests, denied/error/offline/recovery UI tests, accessibility and latency measurements |
| **S6 — Distribution and bootstrap** | Signed package/manifest chain, reproducible builds and staged bootstrap evidence | Provenance verification, independent rebuild, install/upgrade/rollback and release artifact checks |

Do not promote a slice because the corresponding document, schema, mock, Reaper policy or UI control exists. Promotion requires the underlying provider and the evidence in the completion gate.

## 6. Maturity vocabulary

Use these values consistently in manifests, docs, UI and release notes:

- `specified` — a contract or design exists; no implementation claim.
- `policy-tested` — a policy/reference implementation passes its isolated tests.
- `host-tested` — native logic passes host tests; target integration is not implied.
- `implemented` — the named provider exists in the product build.
- `integrated` — the provider is connected to its real caller and lifecycle.
- `target-verified` — the exact target/firmware/device profile passed declared integration tests.
- `release-verified` — required release gates passed on the exact candidate commit and its artifacts are checksummed.

Every claim names the tested architecture, firmware, device/driver and test command when relevant. “Production-ready” is reserved for a release candidate that passes all required gates, not for an architecture freeze.

## 7. Required invariants

- One canonical DAK product identity and one Mora desktop/session centre.
- One authoritative kernel mechanism per responsibility; no duplicate scheduler, storage or capability authority.
- No ambient authority, wildcard grants or privilege inferred from a UI action.
- All user pointers, boot records, driver messages, manifests, archive paths and IPC payloads validated at their boundary.
- Checked arithmetic for every size, range, alignment and offset calculation.
- No blocking or allocation in hard interrupt paths.
- No code generation or hot loading of kernel code, drivers, firmware or ABI from an ordinary user-space action.
- No writes to firmware, raw voltage controls, MMIO or DMA without a qualified provider, explicit capability and recovery plan.
- No untrusted imported source is automatically executed.
- No persistent state migration deletes the legacy copy before the new state is verified and rollback is available.
- No claim of a capability without an executable acceptance test and recorded maturity.

## 8. Immediate repository references

This integration standard is intentionally anchored to existing DAK material:

- Product identity: `foundation/product_identity.h`, `foundation/product_identity.c`, `tests/test_product_identity.c`.
- Naming migration: `docs/DAK_PRODUCT_IDENTITY_V1.md`, `docs/DAK_NAMING_MIGRATION_V1.md`.
- Boot: `dakboot/`, `docs/DAKBOOT_CORE.md`, `tests/test_dakboot_core.c`.
- Capabilities: `DAK/security/capabilities.rpr`, `DAK/security/capability_broker.rpr`.
- Storage and events: `DAK/storage/journal.rpr`, `docs/DAK_RECOVERY_POINT_V1.md`, `docs/DAK_EVENT_JOURNAL_V1.md`.
- Power and GPU recovery: `docs/DAK_AETHER2X_POWER_SUBSYSTEM_V1.md`, `docs/DAK_GPU_FAULT_GUARD_V1.md`.
- Upgrade epoch workbench: `src/dak_upgrade/`, `src/dak_upgrade/README.md` and `tests/test_dak_upgrade_harness.py`.
- Mora: `docs/DAK_MORA_SHELL_CONSOLIDATED_V1.md` and the existing Mora build/test targets.

This list is a navigation map, not a substitute for the repository's local contracts or implementation evidence.


## 9. Transactional update and recovery integration

**AUR (aur/) is the single owner of system update and boot rollback.** It validates
release manifests and architecture/security epochs, writes and verifies the inactive
A/B slot, durably records PREPARED and BOOT_PENDING before arming boot control, confirms
only the candidate slot that actually booted, and retries rollback through idempotent
platform callbacks. The in-memory epoch demo and its parallel rollback log have been
retired; release sequence and A/B transaction identity come from AUR.

AUR now exposes a fixed 64-byte little-endian journal envelope (AUR1, v1). The
envelope serializes transaction ID, release sequence, semantic version, previous and
candidate slots, phase and boot-attempt counters without persisting compiler padding.
CRC32C is checked before a recovered record is accepted. CRC32C detects accidental
corruption only; it is not a signature or publisher-authentication mechanism. The
manifest signature provider, durable storage provider and boot-control provider remain
the trust boundaries.

The other supplied helpers are dissolved into their existing DAK owners rather than
creating parallel system services:

- **Scheduling:** kernel/processor/scheduler.c remains authoritative for priorities,
  deadlines, affinity, virtual runtime and quantum expiry. No second time-slicing
  scheduler is linked into the OS.
- **Graphics:** kernel/graphics/framebuffer_compositor.c remains the owner of
  validated ARGB8888 surfaces, clipping, blending and scanout. The Win32 QA window
  contains only its small local test drawing routines; they are not a second DAK UI
  or compositor.
- **Boundary checks:** kernel/core/invariants.c, boot-info validation and the
  existing framebuffer checks remain authoritative for ranges, alignment,
  overflow and mapped memory.
- **Observability and recovery:** the existing event journal and service-recovery
  contracts own audit and recovery state. AUR emits no false claim of a persistent
  kernel event stream from an in-memory test buffer.

The optional Win32 transaction harness is under aur/tests/ and is built only with
-DDAK_BUILD_WIN32_UPDATE_HARNESS=ON on Windows. It uses in-memory QA providers to
exercise the real AUR state machine; it does not flash storage, change firmware boot
variables, authenticate a real release or ship as a Mora/DAK application.

Run the native AUR contract tests through the repository root CMake/CTest build.
For the optional QA window, configure a Windows build with the option above, then
build dak_aur_win32_update_harness. The harness keys are Space (stage), C (confirm
candidate boot), R (simulate exhausted boot attempts and rollback), and Esc (exit).

---

**DAK SOVEREIGN 2027 — CONTRACT FIRST. EVIDENCE ALWAYS.**
