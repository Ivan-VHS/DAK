# Mobile Backend Foundation — Kaskad

## Decision
Kaskad is a traceable mathematical corpus and computational support project. Mobile backend provides secure access to canonical definitions, claim graph, proof/evidence status and bounded verified computation; it does not turn finite tests into proofs.

## Target architecture
- Canonical corpus, stable claim IDs, schemas and dependency graph remain source of truth.
- Read API for versioned documents, theorem/claim metadata, dependencies, proof status and counterexamples.
- Computation API accepts only registered bounded operations with typed inputs, quotas and reproducibility metadata.
- Mobile client supports reading, search, graph navigation, offline snapshots and evidence inspection.
- Writes/claim changes require authenticated review workflow; client cannot silently mutate canonical mathematical statements.

## Implementation stages and gates
1. Audit canonical K3 syntax, claim registry, schema validators, compute tools and repository policy.
2. Define read/query schemas, corpus version identifiers and provenance.
3. Implement read-only service over canonical files and existing verified tools.
4. Add bounded compute endpoint only for operations with deterministic test vectors.
5. Test dependency integrity, input bounds, version compatibility and proof/evidence labels.
6. Add mobile client/API documentation and offline snapshot format.

## Release acceptance
Every response distinguishes theorem/proof, hypothesis, independent review, finite computation and experiment. No API or UI may upgrade evidence status automatically.
