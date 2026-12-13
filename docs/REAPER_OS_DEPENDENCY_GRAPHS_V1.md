# Reaper OS dependency graphs v1

**Status:** specified architecture and policy contract; package repositories and runtime edges are not active services.  
**Canonical manifest:** `federation/reaper-os-dependency-graph.v1.json`.  
**Schema:** `schemas/reaper-os-dependency-graph.v1.schema.json`.  
**Reaper policy:** `policy/specs/system/os_dependency_graph.rpr`.

## 1. Two separate dependency graphs

Reaper OS has two related but non-interchangeable graphs.

1. **Desktop ↔ Mobile runtime graph** describes data and task flows between two running nodes. It captures direction, power asymmetry, offline behavior, state replication and conflict resolution.
2. **Repository/package graph** describes which package supplies a module, which package dependencies must be present, which platform role a package applies to and when it may be activated.

A runtime peer edge is not a package dependency. A package repository is not an engineering Git repository. The existing Repository OS ontology remains authoritative for source provenance, package repository trust, immutable snapshot lineage and package lifecycle.

The five `repo.*` sources below are recorded as **planned/specified package repositories**. They do not add entries to the active `package_repositories` set and do not imply working network endpoints, mirrors, installers or package servers.

## 2. Desktop ↔ Mobile runtime graph

The two peers have different resource roles:

| Node | Primary role | Constraints |
|---|---|---|
| Desktop | Higher-capacity compute, durable aggregation and snapshot coordination peer | Must remain useful without Mobile; does not assume a live link |
| Mobile | Power-aware mutation, sensor and user-interaction peer | Battery, thermal/power throttling, intermittent connectivity and bounded local storage |

### Desktop → Mobile

Desktop may supply aggregated indexes, sealed snapshots (`SnapshotSealed`), large-state deltas, accepted states and synchronization acknowledgements. Mobile must verify session capability, snapshot integrity, LSN and vector-clock continuity before accepting the data. A snapshot descriptor or a successful transport receipt alone is not proof that its payload is usable.

### Mobile → Desktop

Mobile may send `SET`, `INC`, and `DEL` mutations, sensor/geolocation events, `LinkStatus`, `lamport_ts` and `vector_clock`. Sensor and geolocation data remain subject to explicit session capability and data-scope policy. The peer must not infer receipt or freshness from a cached link status.

### Power-aware task delegation

Mobile may request Desktop to perform indexing or background log analysis when its battery state falls below a **configured** policy threshold or the device is throttled. No numeric threshold is hard-coded by this graph. Offload is admitted only when `LinkStatus=online`; degraded/offline/unknown links lead to a bounded queue or deferral, not silent loss or an unbounded retry loop. The request and result are bound by an idempotent request identity.

## 3. Common package foundation

The dependency graph includes every referenced prerequisite, including `crypto.blake3`, `reaper.primitives`, `storage.snapshot_io`, `hardware.poll`, sensor and power-profile adapters, and `display.viewport_stream`. This avoids unresolved dependencies that were implicit in the initial sketch. `storage.snapshot_io` is deliberately a leaf, bootstrap-capable local storage boundary: it must not depend on `kernel.cryo` or `storage.wal`, otherwise the kernel/WAL startup path would become cyclic.

| Package | Repository | Applies to | Direct dependencies |
|---|---|---|---|
| `crypto.blake3` | `repo.core.os` | Both | — |
| `reaper.primitives` | `repo.core.os` | Both | — |
| `storage.snapshot_io` | `repo.core.os` | Both | — |
| `hardware.poll` | `repo.drivers.hw` | Both | — |
| `hardware.hal.desktop` | `repo.drivers.hw` | Desktop | `hardware.poll`, `kernel.cryo` |
| `hardware.hal.mobile` | `repo.drivers.hw` | Mobile | `hardware.poll`, `kernel.cryo` |
| `storage.wal` | `repo.core.os` | Both | `crypto.blake3`, `storage.snapshot_io` |
| `kernel.cryo` | `repo.core.os` | Both | `hardware.poll`, `storage.wal` |
| `hardware.sensor` | `repo.drivers.hw` | Both | `hardware.poll`, `kernel.cryo` |
| `power.profile` | `repo.drivers.hw` | Both | `hardware.poll`, `kernel.cryo` |
| `transport.quic` | `repo.drivers.hw` | Both | `hardware.poll`, `kernel.cryo` |
| `bus.mesh.rmsp` | `repo.core.os` | Both | `kernel.cryo`, `storage.wal`, `transport.quic` |
| `vault.sync` | `repo.snapshots.vault` | Both | `bus.mesh.rmsp`, `storage.wal` |
| `display.viewport_stream` | `repo.ui.shells` | Both | `hardware.poll` |
| `ui.desktop.shell` | `repo.ui.shells` | Desktop | Mesh, vault, viewport stream and desktop HAL |
| `ui.mobile.shell` | `repo.ui.shells` | Mobile | Mesh, vault, viewport stream and mobile HAL |
| `security.extension_sandbox` | `repo.core.os` | Both | — |
| `ui.plugins` | `repo.community.ext` | Both | Mesh and extension sandbox |

 
**Interface binding:** both shell packages consume `UiCommand` and `SyncState` through `bus.mesh.rmsp`, and consume `ViewportInfo` through `display.viewport_stream`. The selected shell binds to the current `width_dp` and active power/display profile. `reaper.primitives` supplies user-space policy/runtime primitives; it does not turn Reaper code into kernel code or bypass DAK's native capability boundary.

### Activation order

1. **Foundation:** core primitives, BLAKE3, local snapshot I/O, WAL, hardware polling, platform HALs, kernel and QUIC adapter. All package dependencies are resolved before activation; the stage label does not override the package DAG.
2. **Synchronization:** RMSP mesh bus and snapshot vault. The bus does not become ready until kernel events, WAL and QUIC are ready.
3. **Interface:** viewport stream and the role-specific Desktop/Mobile shell. Shell admission waits for mesh, vault, viewport and the matching HAL.
4. **Extensions:** optional plugins in the extension sandbox. Failure or absence never blocks kernel/core boot.

The package graph is a DAG. Unknown package IDs, duplicate IDs, self-dependencies and dependency cycles are rejected before a package plan can proceed.

## 4. WAL, offline outbox and replay

The WAL is the durable boundary between local state mutation and externally visible state:

- Record magic: `RWAL` (`0x5257414C`).
- Frame checksum: BLAKE3.
- Record identity includes local monotonic LSN, Lamport timestamp, session ID, key and operation kind.
- The record is durably appended before the mutation is published to the in-memory index.
- The record is durably appended before a network delta is emitted.
- ACK identity includes session ID, local LSN and operation ID. A durable ACK is recorded before the outbox entry is pruned.
- Replay resumes from the last durable ACK and is idempotent.

Operation-specific coalescing is mandatory:

| Operation | Coalescing / conflict behavior |
|---|---|
| `SET` | Same-key writes may coalesce only using LWW order `(lamport_ts, actor_id)`; actor ID is the deterministic tie-breaker |
| `INC` | Preserve per-actor PN-Counter components; never replace increments with an untracked scalar sum |
| `DEL` | Preserve a tombstone until the required peer-ACK and vector-clock frontier makes compaction safe |

The WAL frame checksum and package/snapshot trust digests are separate integrity domains. This graph names BLAKE3 for WAL frame checksums. The existing Repository OS package/snapshot metadata contract continues to use SHA-256 with RFC 8785 canonical JSON and explicit signature verification. A digest never substitutes for publisher authentication.

## 5. Package repository sources

| Repository | Contents | Trust / compatibility | Offline behavior |
|---|---|---|---|
| `repo.core.os` | `kernel.cryo`, `bus.mesh`, RMSP, WAL and core Reaper primitives | Signed release, ABI `v1.x`, BLAKE3 WAL-frame verification | Last-known-good signed and integrity-checked revision |
| `repo.drivers.hw` | Sensor adapters, power profiles, QUIC and Desktop/Mobile HAL adapters | Target architecture and `kernel.cryo` compatibility | Qualified fallback HAL profile |
| `repo.snapshots.vault` | Sealed snapshots, archival deltas, LSN and vector-clock metadata | Session capability, integrity checks and free-space preflight | Local snapshot replica; remote freshness remains unknown offline |
| `repo.ui.shells` | Desktop/Mobile shells, viewport components and themes | UI shell ABI, `ViewportInfo`, `UiCommand` | Bundled components and themes |
| `repo.community.ext` | Optional extensions, visualization plugins and stream filters | Declared dependencies and node trust policy | Sandboxed; unavailable extensions remain disabled |

The cache directories are metadata in this specification, not evidence that the directories or repository endpoints are provisioned. Repository sources remain `specified` until signed indexes, keys, mirrors, artifact storage, freshness/anti-rollback checks and native clients are implemented and verified.

## 6. Repository resolution and update ordering

The intended plan is:

1. Resolve and verify the core release and target-compatible hardware packages. Preserve the last-known-good state and require the fallback HAL path to be available before changing a device-specific adapter.
2. Validate local snapshot capacity, session permissions, snapshot integrity, LSN and vector-clock lineage. Compare Desktop, Mobile and the local vault without assuming that a disconnected peer is current.
3. Resolve the appropriate UI shell for the current platform role and viewport. Use bundled themes/components offline.
4. Resolve community extensions last and only inside the sandbox. They cannot become a prerequisite for kernel, WAL, mesh or shell boot.

A successful signature check does not replace ABI compatibility, dependency resolution, capability checks or runtime qualification.

## 7. Reaper policy surface

`policy/specs/system/os_dependency_graph.rpr` supplies pure policy functions for repository and package graph shape, DAG checks, platform applicability, dependency readiness, mesh/shell admission, offline cache decisions, mobile offload, mutation/vector-clock validation, conflict strategy, snapshot admission and ACK ordering.

The Reaper module does not fetch packages, mount storage, hash payloads, access sensors, transmit packets, write WAL records or restore snapshots. It returns policy decisions only. The JSON manifest is the machine-readable graph source; the JSON validator checks its graph references and DAG, while Reaper tests exercise the runtime policy surface.

## 8. Maturity and native implementation gates

Current kernel maturity remains unchanged: DAK's Stage 1 boot foundation does not provide a full process model, native service supervisor, durable filesystem, native mesh transport or Desktop/Mobile system session. Therefore this change establishes **specified contracts**, not a functioning distributed OS.

Before promoting any edge to implemented/verified:

- provide authenticated peer identity, per-session capabilities and transport key lifecycle;
- implement the RWAL writer/replay path with ordered durability, torn-tail recovery, integrity verification and power-loss tests;
- implement local snapshot I/O and immutable sealed snapshot records;
- provide a native QUIC transport and bounded RMSP protocol with sequence/ACK replay protection;
- implement per-node HALs and real `LinkStatus`, power and throttle providers;
- implement CRDT mutation/replay with duplicate, reordering, partition and conflict tests;
- implement bounded task offload with cancellation, quotas, request binding and failure recovery;
- add Desktop/Mobile fault-injection tests for offline/online transitions, lost ACKs, duplicate sends, stale snapshots, low storage, low battery and peer restart;
- preserve package provenance and exact versions; no package or extension is automatically executed.

The graph does not relax the DAK kernel/user-space boundary or the existing Repository OS rule that a source checkout, schema or policy result is not a running service.
