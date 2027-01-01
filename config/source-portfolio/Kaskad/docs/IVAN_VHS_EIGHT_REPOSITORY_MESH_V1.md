# Eight-repository mesh participation: Kaskad

**Local owner:** Mathematical theories, claim registry, proofs and computational evidence.  
**Canonical mesh index:** [DAK federation registry](https://github.com/Ivan-VHS/DAK/blob/main/federation/ivan-vhs-ecosystem-mesh.v1.json).  
**Local machine-readable profile:** `federation/ivan-vhs-ecosystem-mesh-peer.v1.json`.

## Ownership

Kaskad remains authoritative for mathematical definitions, axioms, proof bodies, claim IDs and evidence classifications. Its research architecture remains independent: participation in the ecosystem mesh does not imply UI monolithization or write access by peer products.

## Exported capabilities

- `kaskad.claim-registry` — stable claim identifiers, assumptions, dependencies and evidence status.
- `kaskad.formula-passports` — formula definitions, applicability conditions and provenance.
- `kaskad.computational-evidence` — finite computational evidence with explicit scope; never promoted automatically to proof.

## Reciprocal peer links

| Peer | Kaskad may provide | Kaskad may receive | Channel | Status |
|---|---|---|---|---|
| DAK | Claim IDs, formula passports and computational-evidence references | Commit/build/test provenance and explicit research questions | Read-only research workbench / evidence envelope | Specified; runtime not certified |
| Reaper | Claim references, mathematical preconditions and reference vectors | Semantic definitions, IR models and explicit proof obligations | Typed research/evidence references | Specified; runtime not certified |
| Pytyliki | Reference vectors, formula assumptions and model invariants | Exact numeric observations with units, inputs and uncertainty | Computational-evidence envelope | Specified; runtime not certified |
| OPlague | Typed normalization/reference vectors and model constraints | Normalized identifiers, candidate-graph records and provenance | Research/evidence references | Specified; runtime not certified |
| VentuSample | Mathematical models, assumptions and finite reference vectors | Seeded render vectors, DSP parameters, units and measured output metadata | Versioned offline render/evidence artifacts | Specified; runtime not certified |
| Ynifed | Decision trail and rationale references | Claim IDs, proof status and source provenance as read-only context | Stable IDs + local context reference | Specified; runtime not certified |
| MEMENTO | Reminder/task projections linked to claim IDs | Research follow-up references and explicit review dates | Local reference handoff | Specified; runtime not certified |

## Research invariants

- A finite test, numerical observation, benchmark or CI result is not a formal proof.
- Every imported claim keeps assumptions, dependencies, source revision and evidence class.
- A peer can reference claims but cannot rewrite Kaskad axioms, definitions, theorem statements, proof bodies, claim IDs or evidence status.
- Unknown/null values and measurement units must survive every artifact transformation.
- Kaskad remains a read-only research source in host workbench panels; its canonical scientific sources are not edited through a shell integration.

## Verification status

This profile specifies intended exchange surfaces. It does not prove that the seven adapters or their runtime paths are implemented. Each edge remains `specified_not_runtime_certified` until owner-side and consumer-side adapters, positive and negative conformance tests, and exact-revision evidence exist.

**Integration principle:** connect mathematical knowledge to implementation without confusing evidence with proof.
