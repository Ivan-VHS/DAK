# Ivan-VHS Eight-Repository Ecosystem Mesh v1

**Status:** integration baseline / contract design  
**Canonical index:** `federation/ivan-vhs-ecosystem-mesh.v1.json`  
**Authority:** DAK hosts the federation index; each repository remains the authority for its own product domain.

## Purpose

Connect all eight repositories through reciprocal, typed capability handoffs. The goal is a coherent ecosystem in which functions can collaborate across product boundaries without copying ownership, silently invoking peer code, or making unsupported maturity claims.

This is a **complete peer mesh at the contract level**, not a single source tree and not a claim that all 28 links already have production adapters.

## The eight owners

| Repository | Owns | Exports |
|---|---|---|
| [DAK](https://github.com/Ivan-VHS/DAK) | Duck OS, Mora host, system policy, boot and delivery | Host/target context, workbench hosting, release evidence |
| [Reaper](https://github.com/Ivan-VHS/Reaper) | Flow-first systems language, compiler/runtime contracts and tooling | Semantic core, diagnostics, backend capability profile |
| [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | C11 processor systems, bounded measurements and native primitives | Processor profiles, benchmark reports, native ABI |
| [OPlague](https://github.com/Ivan-VHS/OPlague) | Read-only device/package inspection and evidence provenance | Device snapshots, package evidence, candidate graph |
| [VentuSample](https://github.com/Ivan-VHS/VentuSample) | Procedural sample generation and offline DSP | Pack v2, deterministic render evidence, offline DSP |
| [Kaskad](https://github.com/Ivan-VHS/Kaskad) | Mathematics, claims, proofs and computational evidence | Claim registry, formula passports, scoped evidence |
| [Ynifed](https://github.com/Ivan-VHS/Ynifed) | Decision archive, alternatives, temporal graph and audit | Decision snapshots, temporal links, audit chain |
| [MEMENTO](https://github.com/Ivan-VHS/MEMENTO) | RIFT stickers, reminders, history, recovery and outbox | RIFT state, reminder projections, recovery/outbox receipts |

## Mesh topology

Every repository has a reciprocal contract with each of the other seven. Each edge specifies what each side may export, the exchange channel and the boundary that must remain intact. The machine-readable registry contains the full 28-edge matrix.

The initial exchange channels are deliberately conservative: versioned local artifacts, caller-owned C ABI where it already exists, explicitly invoked local tools, and panel-only Mora handoffs. Exact source commits must be pinned before a reproducible federation build. A branch name is not a dependency lock.

## End-to-end functional paths

### System qualification

Pytyliki supplies bounded processor and host measurements. OPlague contributes read-only device/package provenance. Reaper contributes only verified semantic and policy checks. Duck coordinates the host-side result. Ynifed can preserve the decision context, and MEMENTO can expose a manually created follow-up.

### Implementation review

A producer exports the exact revision, changed contract IDs and test evidence. Kaskad receives mathematical claims only with assumptions and source provenance. Ynifed preserves accepted/rejected alternatives and rationale. MEMENTO can link a user-managed follow-up. Duck aggregates pinned source and release evidence after review.

### Offline creative delivery

VentuSample generates from explicit seeds, profiles and parameters, then exports bounded WAV assets and a versioned pack manifest. Other products may exchange metadata, measurements, decisions and task references; **audio generation and DSP implementation remain exclusively in VentuSample**.

### Research-to-implementation

Kaskad publishes stable claim IDs, assumptions and evidence classes. Other projects link exact implementation revisions and test records. Tests, measurements, specifications and mathematical proofs remain separate evidence classes. No downstream panel or reminder can rewrite Kaskad's axioms, proofs or claim status.

## Invariants

1. **Ownership:** the source repository owns its code, schemas, data and release decisions.
2. **No kernel plug-ins by accident:** peer code is never dynamically loaded into the Duck kernel.
3. **Explicit effects:** user-space tools are invoked explicitly; writes and state transitions are validated by the owning product.
4. **Evidence provenance:** each artifact carries source revision, schema version, units, unknown/null semantics and origin.
5. **Read-only hardware boundary:** Pytyliki and OPlague do not gain hardware-write or driver-install privileges through integration.
6. **Audio isolation:** no audio implementation modules migrate out of VentuSample.
7. **Scientific integrity:** a CI result or finite computation is not a proof; only Kaskad owns its claim registry and proof state.
8. **Local-first behavior:** no hidden polling, background sync, implicit network access or unrequested telemetry.
9. **Partial failure:** a flow stops at the failed boundary and retains completed receipts; no silent retry of non-idempotent effects.
10. **Reversibility:** state-changing operations require an owning-product recovery path and explicit user intent.

## Status and adoption

The registry and peer manifests specify the intended mesh. They do **not** certify that all adapters, runtime calls or cross-project tests exist. Each edge remains `specified_not_runtime_certified` until both producer and consumer adapters, schema validation, negative/boundary tests and exact-revision evidence are present.

Implementation order: validate the registry; land the owner-side contract; add the consumer adapter and conformance fixtures; run pair-level tests; then update the edge status with evidence. Never advance every edge merely because one common document exists.
