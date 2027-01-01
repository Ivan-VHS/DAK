# Eight-repository mesh participation: VentuSample

**Local owner:** Deterministic procedural sample generation and offline DSP.  
**Canonical mesh index:** [DAK federation registry](https://github.com/Ivan-VHS/DAK/blob/main/federation/ivan-vhs-ecosystem-mesh.v1.json).  
**Local machine-readable profile:** `federation/ivan-vhs-ecosystem-mesh-peer.v1.json`.

## Ownership

VentuSample is the sole owner of audio generation, audio processing, sample-pack and DSP implementation modules in this mesh.

## Exported capabilities

- `ventu.pack-v2` — Versioned offline sample-pack manifests and bounded WAV assets (owner reference: `schemas/ventusample.pack.v2.schema.json`).
- `ventu.render-evidence` — Seed/config-bound render metrics and reproducibility metadata (owner reference: `docs/VENTUSAMPLE_CREATIVE_SESSION_V1.md`).
- `ventu.offline-dsp` — Offline deterministic DSP-chain outputs; not a real-time host (owner reference: `docs/ARCHITECTURE.md`).

## Reciprocal peer links

| Peer | This repository may provide | This repository may receive | Channel | Status |
|---|---|---|---|---|
| dak | Offline WAV/sample packs and render manifests | Local file/workspace context and supported target metadata | User-selected local file handoff | Specified; runtime not certified |
| reaper | Deterministic render fixtures and pack-manifest examples | Typed metadata/contract references for supported audio-script slices | Versioned artifact exchange | Specified; runtime not certified |
| pytyliki | Offline render benchmark metadata and output metrics | CPU/memory workload profile and bounded performance evidence | Versioned measurement/render reports | Specified; runtime not certified |
| oplague | Pack-file hashes, sizes and declared media metadata | Read-only host-device metadata for user documentation only | Metadata-only local handoff | Specified; runtime not certified |
| kaskad | Seeded render vectors, DSP parameters, units and measured output metadata | Mathematical models, assumptions and finite reference vectors | Versioned offline render/evidence artifacts | Specified; runtime not certified |
| ynifed | Creative-session decisions, preset/seed references and render provenance | Decision snapshots and alternative references | Local context handoff | Specified; runtime not certified |
| memento | Pack/render task references and completion receipts | User-managed task, reminder and recovery projections | Local artifact/panel handoff | Specified; runtime not certified |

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
