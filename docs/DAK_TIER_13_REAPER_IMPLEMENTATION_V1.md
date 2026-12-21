# DAK Tier 13 Reaper policy implementation v1

**Target:** DAK / DuckOS  
**Language:** Reaper (`.rpr`)  
**Status:** Reaper policy implementation; native providers remain unqualified  
**Source proposal:** `DUCKOS KERNEL TIER 13 — Infernal Core`

## 1. Integration decision

Tier 13 is implemented in DAK as five Reaper policy modules. Reaper owns system policy, application/service orchestration and typed admission decisions. Pytyliki and DAK native code retain ownership of boot, kernel execution, physical memory, processor, devices, cryptographic verification, storage media, network transport and other privileged mechanisms.

The submitted Rust-like syntax is not copied into DAK. All new executable source uses the currently integrated `.rpr` grammar: `craft`, `export`, `make`, `vary`, `change`, `yield`, `when`, `otherwise`, `each`, `loop while` and bounded list records.

## 2. Module map

| Tier 13 proposal | DAK Reaper module | Implemented policy |
|---|---|---|
| `omniscient_core` | `policy/specs/kernel/omniscient_core.rpr` | Bounded node observations, graph identity/capacity checks, trend and risk advisories |
| `morph_code` | `policy/specs/runtime/morph_code.rpr` | Usage profiling, candidate promotion, artifact admission and fenced demotion decisions |
| `bio_link` | `policy/specs/applications/bio_link.rpr` | Capsule checkpoint creation, durable-commit ordering, verification and restore admission |
| `global_hive` | `policy/specs/network/global_hive.rpr` | Bounded peer descriptors, trust/resource/capability admission and deterministic placement candidate selection |
| Tier 13 integration | `policy/specs/system/tier13.rpr` | Aggregate contract/provider/target readiness classification |

Every module has a sibling `*_tests.rpr` suite. The dedicated Tier 13 workflow checks sources and runs the suites on both Reaper tree-walk and VM engines.

## 3. Deliberate interpretation of the source proposal

### 3.1 Omniscient core

The implementation is a bounded observation model, not an all-seeing monitor. A node record is:

`[node_id, node_type, health_permille, entropy_permille, monotonic_tick, revision]`

Health and entropy use integer permille values from 0 to 1000. Duplicate nodes, stale revisions, non-monotonic timestamps and capacity overflow are rejected. The result is an advisory classification (nominal, warning, critical or trend), not proof of physical sensor access or an exact 10–15 second failure forecast.

Actual ingestion requires an authenticated, bounded DAK provider with provenance, clock and quota checks.

### 3.2 Morphing code

The implementation describes code-tier policy only. Segment records distinguish interpreted, native-candidate, native-verified and quarantined states. Usage thresholds may request candidate compilation, but a native artifact is admitted only after provider availability, target compatibility, ABI compatibility, trusted signature evidence and an execution fence are supplied.

No JIT compiler, executable memory manager, binary emitter, live code patcher or artifact reclamation is claimed. A failed or unavailable native backend leaves execution in the interpreted tier.

### 3.3 Bio link

For DAK, the capsule boundary is an application/runtime state capsule. `bio_link` is retained as the source proposal's module name, but its Reaper implementation handles versioned checkpoints and restore points—not consciousness transfer, neural implants, cryogenic control or biological revival.

A checkpoint record is:

`[snapshot_id, capsule_id, generation, schema_version, payload_bytes, digest, state, parent_generation, idempotency_key]`

The policy orders payload persistence, metadata flush, digest/signature verification and commit-marker persistence. The native storage provider owns actual durability, fsync/flush semantics, digest computation, signature verification and recovery after media failure. Restore requires a committed checkpoint, compatible schema, verified evidence, expected-generation match, a provider and an OS-issued capability.

### 3.4 Global hive

The implementation is a federation admission policy, not a planetary network or blockchain. Peer descriptors are bounded and selected deterministically by verified trust, resource availability and requested capabilities. Remote task routing requires explicit consent and trusted signature-verification evidence.

The current DAK Reaper backend binding sets `network_mode: disabled`; therefore these functions produce policy decisions only. No socket, broadcast, remote execution, consensus ledger or automatic knowledge merge is enabled. Accepted knowledge is delegated to the existing versioned CRDT provider boundary.

### 3.5 Tier 13 readiness

A set of valid Reaper contracts is not a ready operating system. `tier13_status` distinguishes:
- `contract-failed`;
- `policy-contracts-ready-providers-pending`;
- `provider-attested-host-only`;
- `target-qualified`.

The final state requires independently supplied target qualification evidence. A Reaper boolean or source-file presence alone cannot establish that evidence.

## 4. Ownership and reuse

The new modules compose existing DAK contracts rather than duplicating them:

- `policy/specs/kernel/telemetry.rpr` — bounded telemetry records and pressure policies;
- `policy/specs/storage/journal.rpr` — write/flush/commit ordering decisions;
- `policy/specs/storage/history.rpr` — branchable local state history;
- `policy/specs/storage/crdt.rpr` — deterministic LWW register merge;
- `policy/specs/security/capability_broker.rpr` — explicit, default-deny grants;
- `policy/specs/services/supervisor.rpr` — finite lifecycle restart policy.

Reaper does not grant capabilities. DAK/Pytyliki native boundaries validate the principal, handle, capability, generation, input size and operation again before side effects.

## 5. Verification

From the DAK repository root, with the repository's pinned Reaper source available at `projects/reaper`:

```sh
export PYTHONPATH="$PWD/projects/reaper"

python -m reaper --check policy/specs/kernel/omniscient_core.rpr
python -m reaper --check policy/specs/runtime/morph_code.rpr
python -m reaper --check policy/specs/applications/bio_link.rpr
python -m reaper --check policy/specs/network/global_hive.rpr
python -m reaper --check policy/specs/system/tier13.rpr

python -m reaper policy/specs/kernel/omniscient_core_tests.rpr
python -m reaper policy/specs/runtime/morph_code_tests.rpr
python -m reaper policy/specs/applications/bio_link_tests.rpr
python -m reaper policy/specs/network/global_hive_tests.rpr
python -m reaper policy/specs/system/tier13_tests.rpr

python -m reaper --engine vm policy/specs/kernel/omniscient_core_tests.rpr
python -m reaper --engine vm policy/specs/runtime/morph_code_tests.rpr
python -m reaper --engine vm policy/specs/applications/bio_link_tests.rpr
python -m reaper --engine vm policy/specs/network/global_hive_tests.rpr
python -m reaper --engine vm policy/specs/system/tier13_tests.rpr
```

The dedicated `.github/workflows/dak-tier13-reaper.yml` runs these source and test gates. A successful Reaper policy test is evidence only for the tested reference/VM behavior. It is not QEMU, hardware, storage durability, JIT or network-provider evidence.

## 6. Remaining native gates

1. Authenticated telemetry ingestion and monotonic clock provenance.
2. Typed IR, source-map, effect and target-profile qualification before native code-tier promotion.
3. A durable capsule checkpoint provider with crash-injection and restore-readback tests.
4. Trusted signature and capability verification at the DAK native boundary.
5. Federation transport, peer identity, replay protection, rate limits and CRDT persistence.
6. QEMU/target integration evidence for any feature advertised as native or freestanding.

Until these gates pass, Tier 13 is a Reaper policy architecture and testable reference model—not an autonomous kernel, physical-world interface or production global hive.
