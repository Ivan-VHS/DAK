# NEXT-10: DAK Reaper Mesh Sync Protocol v1

**Task:** Integrate RMSP v1 as a DAK-owned user-space synchronization service contract.
**Branch:** feat/rmsp-v1-dak-mesh-sync
**Baseline:** main@50b14dcd79c7fb98a6792ee8af5bb5f7d787937c
**Scope:** normative protocol, Reaper policy mirror, wire schema, focused conformance tests, CI and documentation.
**Non-goal:** implementing a production QUIC stack, native sockets, credential provisioning, durable mobile storage, or claiming a running service.

## Known / Inferred / Unknown

### Known
- DAK owns OS policy enforcement, kernel authority, process/service lifecycle and native enforcement.
- Reaper owns typed service policy and deterministic admission contracts.
- Pytyliki owns low-level/native mechanisms under explicit contracts.
- DAK's network stack is specified-only; network transport and NIC/packet path are not implemented.
- DAK already has bounded IPC, service-supervisor, event-journal, CRDT and network-policy foundations.
- The current DAK mainline includes Tier 13 `global_hive.rpr` for peer consent, verifier evidence, freshness, trust, resource and capability admission; RMSP must compose it instead of adding a second federation trust registry.
- The existing service catalog is a historical NEXUS artifact; do not extend it as though it were a new canonical DAK registry.

### Inferred
- RMSP belongs in the user-space system-service layer, above QUIC/UDP and authenticated local IPC.
- QUIC/TLS authenticates the live connection; BLAKE3 is an application content digest. CRC32C is diagnostic error detection only and is never an authenticity mechanism.
- A device role in a packet is a claim; authorization and deterministic tie-break rank must come from authenticated peer registration and policy.
- Generation-bound replica sequences and operation IDs are needed for deduplication; Lamport clocks alone do not identify missing operations or establish causality.
- Vector-clock causality must be evaluated before deterministic conflict tie-breaks.
- CRDT increments must be represented by per-replica components/unique operation IDs, not replayable arithmetic current + delta.

### Unknown
- Which production QUIC implementation and TLS credential provider will be selected.
- Whether future target sockets are provided by a native DAK stack, host adapter, or separately qualified library.
- Exact persistent ring-journal implementation and mobile keystore integration.
- Final QUIC library, device-identity provider, key storage, network backend and durable journal integration.

## Rolling forecast

| # | Stage / outcome | Dependency and reason | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Inspect DAK ownership, networking, IPC, journal, CRDT and service contracts | Required before selecting the owning layer | Source paths and maturity boundaries recorded here | Existing documents may be historical or stale; prefer source + current workflow | High | Verified |
| 2 | Freeze RMSP v1 invariants and protocol boundaries | Depends on stage 1 | `docs/DAK_MESH_SYNC_PROTOCOL_V1.md` defines QUIC, identity, clocks, delivery, merge and mobile rules | Avoid claiming transport implementation | High | Verified |
| 3 | Publish normative DAK RMSP specification | Depends on stage 2 | `docs/DAK_MESH_SYNC_PROTOCOL_V1.md` includes framing, handshake, delivery, recovery and security | Ensure no conflict with existing event journal / IPC contracts | High | Verified |
| 4 | Publish strict versioned wire schema | Depends on stage 3 | `schemas/rmsp.sync.v1.schema.json` validates header, bounded DeltaBatch and typed HELLO/ACK/NACK/snapshot control bodies | Keep JSON diagnostic form distinct from canonical CBOR wire bytes | High | Implemented — verification pending |
| 5 | Add Reaper policy mirror | Depends on stage 2 | `policy/specs/network/rmsp.rpr` validates clocks, operations, ACK eligibility, scalar conflict selection and PN-Counter componentwise-max merges | Reaper syntax/semantics still require tree-walk/VM execution evidence | Medium | Implemented — verification pending |
| 6 | Add positive, negative and edge conformance cases | Depends on stage 5 | Core RMSP, typed frame/schema, and cross-field clock/sequence tests cover positive/negative cases | Interpreter syntax/feature gaps may require simplifying policy surface | Medium | Implemented — verification pending |
| 7 | Compose Global Hive peer admission | Depends on stages 5–6 | `policy/specs/network/rmsp_federation.rpr` adapts `global_hive.rpr`; tests reject absent consent, unverified/stale peers, missing capabilities and identity mismatch | Global Hive is policy-only; native verifier, capability broker and transport remain separate | High | Implemented — verification pending |
| 8 | Add isolated RMSP CI and update ownership docs | Depends on stages 6–7 | `.github/workflows/rmsp-v1-contracts.yml` checks RMSP + federation adapter + Global Hive on tree-walk/VM; DAK docs link the existing provider | Toolchain/import path or runner queue may delay evidence | Medium | Implemented — CI pending |
| 9 | Validate schema and review change set | Depends on all implementation stages | CI result, schema unit test, Reaper tree-walk/VM result and complete diff review | Remote CI may expose runtime syntax or import-path gaps | Medium | In progress |
| 10 | Deliver a reviewable PR and refreshed horizon | Depends on stage 9 | PR links every file and reports implemented vs. specified-only | Native QUIC runtime remains explicitly blocked | High | Ready |

## Protocol decisions to preserve

1. **Transport:** QUIC v1 with ALPN rmsp/1; TLS 1.3 peer authentication. Use independent streams for control and reliable delta/snapshot traffic. Connection migration is attempted only with path validation; a reconnect is always recoverable from the durable outbox.
2. **Identity:** authenticated principal + device generation + session epoch. Header role is informational; role, authority and tie-break rank are resolved from the trusted peer registry.
3. **Ordering:** Lamport clock for deterministic event ordering; vector clock keyed by device-generation replica ID for causal comparison; per-replica monotonic sequence and stable operation ID for gap detection and replay rejection.
4. **Delivery:** at-least-once transmission with idempotent apply. ACK follows atomic state/journal commit, not merely packet receipt. NACK requests bounded missing ranges.
5. **Conflict:** causality first, then a stable policy-defined LWW order for scalar registers. PN-Counter uses per-replica positive/negative components; documents use an explicit CRDT or 3-way merge; snapshots are immutable.
6. **Integrity:** QUIC/TLS protects the live channel. BLAKE3 identifies canonical application content. CRC32C is optional diagnostics and does not establish trust. Detached signatures are only needed for exported/offline artifacts or a reviewed relay model.
7. **Mobile:** persist mutations before send; coalesce replaceable latest-value state only. Never discard counter increments, document operations, deletes, audit events or snapshot seals. Apply byte, count, age and battery budgets.
8. **Authority:** kernel policy signals and device safety guards cannot be overridden by a remote UI peer. No remote packet carries authority merely by asserting Desktop.

## Completion report — implementation pass

**Implemented in this branch:** normative specification; strict decoded-frame JSON Schema for typed handshake/control/snapshot bodies; Reaper policy mirror including idempotent PN-Counter component merge; RMSP federation adapter reusing Tier 13 Global Hive peer admission; core and federation conformance cases; Python JSON Schema tests including cross-field sequence checks; isolated RMSP/Global Hive tree-walk and VM workflow; system-service and kernel/user-space boundary docs; proposed ADR-0003; documentation indexes; implementation maturity record. Pull request: #394.

**Not yet verified:** Reaper source parsing and tree-walk/VM execution for RMSP and Global Hive adapter, plus the Python Draft 2020-12 schema suite. GitHub Actions runs are created by the push/PR events; inspect the latest head-SHA run before marking tests passed. Do not claim success while jobs are queued or pending.

**Specified-only blockers:** production QUIC/TLS provider, authenticated DAK device identity and key storage, native network/socket path, supervised service/IPC/capability integration, durable outboxes and atomic state journals, BLAKE3/canonical-CBOR codec, CRDT runtime and target-specific loss/reconnect/power/security testing.

**Decision update:** deterministic CBOR is selected for the binary wire representation; JSON Schema describes only the decoded diagnostic/interchange envelope. QUIC library and native DAK network integration remain open decisions.

Do not mark a specified contract as a working network service.