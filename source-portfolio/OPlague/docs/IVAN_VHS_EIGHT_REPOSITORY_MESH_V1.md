# Eight-repository mesh participation: OPlague

**Local owner:** Read-only device, driver-package and hardware evidence workbench.  
**Canonical mesh index:** [DAK federation registry](https://github.com/Ivan-VHS/DAK/blob/main/federation/ivan-vhs-ecosystem-mesh.v1.json).  
**Local machine-readable profile:** `federation/ivan-vhs-ecosystem-mesh-peer.v1.json`.

## Ownership

OPlague owns read-only device/package inspection, candidate matching and evidence provenance; it does not install or execute drivers.

## Exported capabilities

- `oplague.device-snapshot` — Versioned read-only device inventory and source-attributed telemetry (owner reference: `docs/FEATURES.md`).
- `oplague.package-evidence` — Bounded INF/ZIP/UDRV package inspection and integrity evidence (owner reference: `docs/OPLAGUE_EVIDENCE_CASE_V1.md`).
- `oplague.candidate-graph` — Hardware-ID candidate relationships; not compatibility certification (owner reference: `docs/DEVICE_COMPATIBILITY_GRAPH.md`).

## Reciprocal peer links

| Peer | This repository may provide | This repository may receive | Channel | Status |
|---|---|---|---|---|
| dak | Read-only device/package snapshots and candidate graphs | OS/device context and user-selected inspection scope | Versioned local evidence report | Specified; runtime not certified |
| reaper | Device/package evidence records for policy review | Typed read-only inspection policies and parser/diagnostic references | Reaper source contract + versioned report | Specified; runtime not certified |
| pytyliki | Read-only inventory, package metadata and telemetry provenance | Processor/topology context and bounded measurement reports | Versioned reports | Specified; runtime not certified |
| ventusample | Read-only host-device metadata for user documentation only | Pack-file hashes, sizes and declared media metadata | Metadata-only local handoff | Specified; runtime not certified |
| kaskad | Normalized identifiers, candidate-graph records and provenance | Typed normalization/reference vectors and model constraints | Research/evidence references | Specified; runtime not certified |
| ynifed | Inspection case IDs, package snapshots and evidence digests | Decision snapshots and lifecycle rationale | Local context handoff | Specified; runtime not certified |
| memento | User-selected inspection findings as attention items | Task/sticker references and reminder projections | Local artifact/panel handoff | Specified; runtime not certified |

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
