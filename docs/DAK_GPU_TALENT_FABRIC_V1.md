# DAK GPU Talent Fabric v1

**Canonical owner:** DAK  
**Policy language:** Reaper  
**Scope:** GPU discovery, program decoding, talent composition, pre-program state, bus-fabric diagnosis, dropout recovery and consent-gated neural optimization.  
**Maturity:** architecture specification. Native GPU drivers, device submission, privileged bus repair and cloud execution are not delivered by this document.

## 1. Objective

DAK GPU Talent Fabric defines one auditable path from a GPU program artifact to validated device completion and recovery:

`discover → identify → decode → preflight → compose → plan → submit → observe → recover/complete → optimize`

The path must be traceable across the compiler/toolchain, device broker, driver, memory manager, bus topology, execution queues, telemetry and recovery journal. A stage is not considered complete merely because a UI, policy or host-side simulator reports success.

The term **programmer decoding** means end-to-end decoding and inspection of GPU programming artifacts and dispatch descriptions: shader source, intermediate representation, executable shader containers, pipeline layouts, command buffers, queue submissions and their provenance. It does not authorize firmware flashing, undocumented microcode extraction, arbitrary register writes or reverse-engineering a vendor security boundary.

## 2. Ownership and execution boundary

| Layer | DAK responsibility | Boundary |
|---|---|---|
| Kernel device authority | Device identity, MMIO mappings, interrupt/DMA ownership, IOMMU domains, queue isolation, reset authorization | Only a qualified native provider may perform privileged operations |
| GPU driver/provider | Vendor/API-specific enumeration, compilation hooks, queue submission, fences, cache coherency and approved reset methods | Must be versioned, signed and target-qualified |
| GPU broker | Device sessions, resource admission, talent graph planning, queue arbitration, recovery orchestration and audit | User-space orchestration cannot grant kernel capabilities |
| Bus-fabric inspector | Read-only topology and link diagnosis, bridge/path decomposition, resource-window and error evidence | No blind PCI configuration writes or physical rework |
| MORA | Diagnostics, consent, performance profiles, recovery status and rollback controls | UI state is not hardware evidence |
| Reaper | Deterministic validation and planning contracts for artifacts, talent graphs, preflight and recovery decisions | Reaper does not perform MMIO, DMA, IRQ programming, driver loading or GPU submission |
| Pytyliki / approved providers | Read-only processor, topology and resource evidence; target-specific capacity data | Recommendations do not tune voltage, clocks, firmware or drivers |

## 3. End-to-end program decoding

Every accepted GPU program is represented by a versioned artifact envelope. The minimum logical fields are:

- artifact identity and schema version;
- source/build provenance, content digest and compiler/toolchain identity;
- target device family, architecture and ABI/API profile;
- source language and decoded format, shader stage and entry point;
- resource bindings, descriptor layout, push-constant/uniform layout and memory requirements;
- intermediate representation and source-map/debug metadata when available;
- validation result, warnings, unsupported features and the exact decoder version.

The decoder pipeline records each transformation as an immutable, provenance-linked stage:

1. identify the input format and target profile;
2. validate lengths, offsets, sections, alignment and declared resources before parsing;
3. decode only documented, supported source and intermediate formats;
4. preserve source locations and artifact digests through lowering;
5. validate pipeline layouts, stage compatibility, resource access and capability requests;
6. produce a dispatch plan that the native provider must independently validate.

Unknown, malformed, unsigned or vendor-private payloads remain opaque and are rejected or quarantined according to policy. A parser must never treat an unknown opcode, extension or firmware block as a safe no-op.

## 4. Open-ended Talent Fabric

A **talent** is a typed, versioned unit of GPU work or supporting ability. Examples include program decoding, shader validation, graph partitioning, CPU/GPU placement, memory planning, transfer planning, queue scheduling, bus inspection, telemetry interpretation, context checkpointing, link recovery, CPU fallback and neural optimization.

A talent descriptor carries:

`[id, version, input_types, output_types, dependencies, backend_set, effects, resource_budget, evidence, maturity]`

The registry is open-ended: it has no arbitrary four-talent or fixed-catalogue ceiling. Talents compose into a dependency DAG; incompatible types, cycles, missing providers, stale evidence and unsupported effects make a plan invalid. The graph for any one operation is still bounded by caller-supplied node, memory, time and queue budgets derived from the target and checked for overflow. “Open-ended” means extensible architecture, not infinite memory or unbounded execution.

A talent is a description and a planning unit, **not** a security capability. The DAK capability broker independently authorizes every privileged effect. A talent cannot grant itself DMA, MMIO, reset, network or cloud access.

## 5. Pre-program state of each part

Before a GPU component, queue, memory pool or bus segment is armed, DAK captures a generation-bound **PreProgram Snapshot**. It records:

- stable device and component identity, parent bus path and provider/driver versions;
- device readiness, reset generation and current health state;
- firmware identity and signature-verification evidence supplied by a trusted provider;
- BAR/resource-window descriptions, IOMMU domain and DMA constraints;
- memory capacity and current reservations, queue inventory and queue ownership;
- link width/rate/state, supported transfer path and relevant error counters;
- thermal/power safety state when a trustworthy sensor provider exists;
- target ABI, artifact digest, requested effects, consent and rollback/checkpoint reference.

The state machine is:

`unknown → discovered → identified → inspected → preflight_ready → staged → armed → active`

A transition requires a fresh snapshot with the same device generation and matching artifact/driver/ABI identities. Missing sensor data is `unknown`, not “healthy”. A device replacement, reset, link retrain, driver change or firmware change invalidates the old generation. No program is submitted from a stale or incomplete preflight snapshot.

Here, `armed` means that a validated dispatch is ready for an approved queue; it does not mean that a physical chip has been flashed or reprogrammed.

## 6. Bus-fabric decomposition and diagnosis

“Расчиповка шин” is implemented as **bus-fabric decomposition**: represent a transfer path as independently inspectable segments rather than treating the whole route as one opaque GPU connection.

The topology model can include the root complex, bridges/switches, GPU endpoint, BAR windows, IOMMU/DMA domain, host memory, device memory, display path and peer-device links when actually exposed by the platform. Each edge records its bus/protocol identity, direction, width/rate, negotiated state, bandwidth evidence, ownership, error counters, coherency requirements and source provenance.

The inspector must distinguish:
- physical link loss from queue timeout or driver failure;
- link retraining from a device reset;
- bandwidth saturation from malformed transactions;
- host/device memory pressure from a bus-path bottleneck;
- unavailable counters from a zero-error measurement.

Initial implementation is read-only. Link retraining, bridge reset, PCI configuration changes, lane remapping and firmware operations require a separate platform-specific capability, a documented procedure, a recovery image and hardware qualification. No generic “repair bus” command may write to arbitrary registers.

## 7. Dropout correction and recovery

A dropout can originate from device disappearance, PCIe link degradation, queue/fence timeout, provider crash, invalid mapping, device fault or thermal/power protection. Recovery is a state machine, not a blind retry:

`healthy → suspect → quiescing → isolated → reset_pending → reenumerating → revalidated → restored`

Alternative terminal states are `cpu_fallback` and `quarantined`.

Required sequence:

1. stop new dispatches to the affected device or queue;
2. preserve the event, device generation, outstanding fences and last trusted snapshot;
3. classify each outstanding submission as completed, failed or outcome-unknown;
4. prevent reuse of stale DMA mappings and revoke the old device generation;
5. use only a documented, authorized reset/rebind method;
6. re-enumerate the path and rebuild a fresh pre-program snapshot;
7. restore only validated checkpoints; replay only work explicitly classified as idempotent;
8. resume on the GPU, fall back to CPU, or quarantine the device.

A timed-out command is not automatically safe to replay. Recovery has a bounded retry/time budget and a durable audit trail. If reset authority, device identity, mapping validity or data integrity is uncertain, fail closed and use a safe fallback. Never disable thermal protection, IOMMU isolation or kernel-critical work to keep a GPU job running.

## 8. Cloud automatic neural system strengthening

The optimization loop is local-first:

`observe → analyze → propose → validate → shadow-test → approve → canary → keep/rollback`

Local inference and telemetry aggregation are the default. A cloud worker is available only through an explicit, revocable opt-in contract. Before export, DAK minimizes and redacts data; raw source, shader binaries, memory contents, user files, credentials and device identifiers are not uploaded by default.

A cloud result is an **Optimization Proposal**, not a command. It must bind the model/version, policy revision, evidence window, target profile, expected benefit, regression bounds, artifact digest and signature/provenance. Reaper validates the proposal; DAK then runs deterministic checks and a shadow/canary comparison before any reversible profile change. The local capability broker remains the only authority for execution.

Cloud optimization may recommend kernel specialization, graph partitioning, queue placement, transfer batching, cache/layout choices or background-work scheduling. It may not autonomously flash firmware, install drivers, change voltage/clock limits, rewrite kernel code, weaken security controls or move a workload to a remote node without separate consent and provider qualification. Existing local-only Reaper Neural Systems v1 remains local-only; this specification does not silently relax it.

## 9. Capacity, accounting and safety invariants

- Use target-width address and size types for addressable resources, `u64` for stable counters/byte totals where defined by the ABI, and wider checked aggregation where the contract requires it. Reject overflow; never wrap.
- Discover queue counts, memory capacity, lane width and device limits from a trusted provider. Do not hard-code a universal “maximum four”.
- Keep the open talent registry separate from per-job admission budgets. Every graph, transfer, queue wait and recovery attempt has explicit limits.
- Track host memory, device memory, pinned memory, DMA mappings, transfers and queue occupancy independently; reserve before submission and release only after verified completion or teardown.
- Require generation checks and provenance on telemetry. Unknown, stale or untrusted evidence cannot authorize a hardware effect.
- Preserve deterministic CPU fallback and a no-cloud operation mode.

## 10. Implementation and acceptance gates

The specification is accepted as architecture only. Implementation must proceed through independently testable gates:

1. versioned device/artifact/talent/preflight/bus/recovery records and validators;
2. offline decoder tests for supported formats, malformed input and provenance preservation;
3. fake-provider tests for topology, queue admission, stale generations and overflow;
4. native read-only device and bus discovery on named hardware/driver combinations;
5. queue submission, fences, memory lifecycle and DMA isolation with a qualified provider;
6. simulated and physical dropout tests, proving that stale mappings are revoked and non-idempotent work is not replayed;
7. local neural proposal validation, followed by opt-in cloud privacy, signing, reproducibility and rollback tests;
8. CI and hardware evidence for each supported GPU, API, firmware and kernel combination.

Until these gates pass, GPU execution, bus repair, automatic device recovery and cloud acceleration remain **DESIGN/GATE**, not shipped DAK kernel capabilities.
