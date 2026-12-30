# Eight-repository mesh participation: Pytyliki

**Local owner:** C11 processor-systems workstation, bounded measurements and native low-level primitives.  
**Canonical mesh index:** [DAK federation registry](https://github.com/Ivan-VHS/DAK/blob/main/federation/ivan-vhs-ecosystem-mesh.v1.json).  
**Local machine-readable profile:** `federation/ivan-vhs-ecosystem-mesh-peer.v1.json`.

## Ownership

Pytyliki owns processor discovery, bounded measurement, native C11 primitives and its versioned evidence ABI.

## Exported capabilities

- `pytyliki.processor-profile` — Processor, ISA and topology observations with platform limits (owner reference: `docs/FEATURES.md`).
- `pytyliki.benchmark-report` — Bounded reproducible CPU/memory workload reports (owner reference: `docs/PYTYLIKI_TRACE_LEDGER_V1.md`).
- `pytyliki.native-abi` — Caller-owned C ABI and structured report exchange (owner reference: `docs/BACKEND_RUNTIME_V1.md`).

## Reciprocal peer links

| Peer | This repository may provide | This repository may receive | Channel | Status |
|---|---|---|---|---|
| dak | Processor/topology observations and bounded benchmark reports | Host/OS context and user-selected measurement requests | C ABI or versioned local report | Specified; runtime not certified |
| reaper | Processor-target profiles and native ABI evidence | Semantic/diagnostic contract references for supported source slices | Versioned contracts + C ABI | Specified; runtime not certified |
| oplague | Processor/topology context and bounded measurement reports | Read-only inventory, package metadata and telemetry provenance | Versioned reports | Specified; runtime not certified |
| ventusample | CPU/memory workload profile and bounded performance evidence | Offline render benchmark metadata and output metrics | Versioned measurement/render reports | Specified; runtime not certified |
| kaskad | Exact numeric observations with units, inputs and uncertainty | Reference vectors, formula assumptions and model invariants | Computational-evidence envelope | Specified; runtime not certified |
| ynifed | Benchmark-run IDs, configuration and result provenance | Decision context and snapshot references | Local context handoff | Specified; runtime not certified |
| memento | Measurement result references and optional follow-up context | User-managed reminder and task state | Local artifact/panel handoff | Specified; runtime not certified |

## Required boundaries

- This repository remains authoritative for its own source code, schemas, tests, data and release.
- A peer may consume only the published contract/artifact, not private implementation state.
- Every runtime connection requires an owner-side adapter, a consumer-side adapter and exact-revision conformance evidence.
- No peer code is loaded or executed implicitly. Local tools are invoked only through their documented user-space boundary.
- Hardware/device operations remain read-only unless a separate owner-reviewed contract explicitly states otherwise.
- Audio generation and DSP implementation are owned only by VentuSample.
- Kaskad retains exclusive authority over mathematical definitions, proofs, claim identifiers and evidence classifications.
- User-owned state changes require an explicit gesture, validation and a recovery receipt.

## Verification status

This page and its JSON profile describe the intended exchange surface. They do not prove that all seven peer adapters or the corresponding runtime paths are implemented. The machine-readable profile deliberately records `specified_not_runtime_certified`. Do not advertise a link as operational until producer and consumer tests pass on exact pinned revisions.

**Integration principle:** exchange useful capabilities; never exchange ownership or implicit authority.
