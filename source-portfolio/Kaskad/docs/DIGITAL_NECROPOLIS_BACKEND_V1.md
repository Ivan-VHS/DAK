# Digital Necropolis — Kaskad Research Archive v1

**Role:** Documentation-first archival contract for mathematical source, claims and computational evidence.  
**Status:** Research/data profile only; no application backend or new runtime is introduced.

## Purpose

Kaskad preserves a versioned research corpus: definitions, axioms, assumptions, theorems, proofs, conjectures, counterexamples, computational observations, datasets, exact reference vectors and review records. The archive protects source history and evidence lineage without changing mathematical content.

A research record is not a digital person or a reproduced consciousness. The "archive subject" is a claim, proof artifact, research note, data fixture or reproducible experiment.

## Permanent scope boundary

Kaskad remains mathematics-first and documentation-first. It does not become an operating system, programming language, IDE, driver tool, SaaS product or general-purpose archive application. Its executable supporting tools remain optional and must follow the repository's separate runtime decision policy.

Never edit an axiom, definition, theorem, proof or research claim as a side effect of an archive migration. A migration may add a provenance wrapper or cross-reference, but the source statement remains authoritative.

## Existing implementation to reuse

- The computational evidence envelope records model revision, inputs, results, evidence, precision and provenance.
- Claim registries and dependency graphs preserve stable identifiers and typed relations.
- K3 serialization remains canonical and independent from archive envelope semantics.
- Reproducibility policies already distinguish exact arithmetic, interval bounds, approximations, deterministic seeds, PRNG identifiers, dataset checksums and code revisions.

Do not create a second claim registry, flatten independent research programs into one axiom system, or equate a finite computational check with a proof.

## Provider contract

Provider ID: `kaskad.evidence_registry`  
Domain schema: `schemas/kaskad.digital-necropolis-domain.v1.schema.json`

The common Reaper envelope contains storage/provider location, integrity digest, archive lifecycle and repository provenance. Kaskad domain metadata records:
- canonical record ID and record kind;
- source revision and source path;
- parent/dependency record IDs;
- epistemic status, proof state and independent-review state;
- computational evidence envelope reference, dataset hash, seed and PRNG;
- explicit `computation_is_proof: false`.

Archive lifecycle state and mathematical epistemic status are orthogonal. A sealed record may still be a conjecture, an open problem, a rejected claim or an unreviewed observation.

## Required behavior

1. **Capture:** index a source record without rewriting it.
2. **Link:** record revision-pinned parents and dependency IDs.
3. **Seal:** preserve the exact source artifact and checksum.
4. **Reproduce:** retain the code revision, data checksum, numeric precision, seed and PRNG where applicable.
5. **Review:** attach independent-review evidence as a new revision; do not overwrite a previous assessment.
6. **Restore:** recover source and evidence artifacts into a new working revision with provenance.
7. **Migrate:** move archive copies without changing canonical mathematics, K3 notation or citation attribution.

## Invariants

- Source documents and structured mathematical claims remain authoritative.
- Computational observations, empirical measurements, numerical estimates and proofs remain distinct statuses.
- Exact arithmetic is not silently converted to floating point.
- Unknown assumptions or open proof obligations remain explicit.
- Archive verification is not theorem verification.
- External scientific recognition, accreditation or DOI claims require external evidence; storage status cannot promote them.
- Cross-repository links retain their project-specific mathematical meaning and do not create a new universal axiom system.

## Integration boundary

Reaper may orchestrate typed archive records and deterministic report assembly. Pytyliki may provide bounded arithmetic or finite reference-vector processing where already specified. Kaskad owns mathematical source, claim semantics, evidence classification and research attribution. DAK is not a mandatory runtime dependency for this repository.

## NEXT-10 implementation horizon

| Stage | Deliverable and gate | Confidence | Status |
|---|---|---:|---|
| 1. Domain schema | Claim/proof/evidence states validate independently from archive state | High | In progress |
| 2. Record mapping | Canonical IDs and source paths map to archive records without renaming | High | Predicted |
| 3. Revision provenance | Every archived item binds to an exact Git revision | High | Predicted |
| 4. Dependency preservation | Parent/claim dependency graph is reconstructed with no missing edges | Medium | Predicted |
| 5. Evidence envelope link | Computational evidence retains precision, seed, PRNG and dataset checksum | High | Predicted |
| 6. Immutable source capture | Archive operation does not alter source mathematical files | High | Predicted |
| 7. Independent review history | Review states are append-only and revision-scoped | Medium | Predicted |
| 8. Restore verification | Restored sources compare byte-for-byte and preserve citations | Medium | Predicted |
| 9. Cross-repo traceability | Reaper/Pytyliki/DAK/VentuSample links remain typed and scope-bounded | Medium | Predicted |
| 10. Research archive conformance | Schema and migration fixtures pass with no epistemic promotion | Low | Predicted |

### Known / inferred / unknown

- **Known:** Kaskad defines a versioned computational evidence envelope, claim graph, exact K3 serialization and a strict research scope boundary.
- **Inferred:** archive envelopes can index those records without changing their semantics.
- **Unknown:** long-term storage medium, external signature/key provider and cross-project custody policy; none is required for the documentation-first contract stage.

## Non-goals

No theorem generator, autonomous proof claim, scientific-status promotion, new mathematical runtime, third-language archive service, general-purpose cloud storage or human-consciousness representation is introduced.
