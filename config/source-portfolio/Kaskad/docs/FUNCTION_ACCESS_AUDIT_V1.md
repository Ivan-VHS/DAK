# Kaskad Function Access Audit v1

**Scope:** static research portal, mathematical documentation, claim/evidence registries, formal and computational materials.

## Current access model

Kaskad is intentionally a mathematics-first research corpus, not an IDE or general-purpose application. The current `site/index.html` is a read-only navigation projection with sections for the K3 core, research programmes, evidence and the research library. Canonical mathematical definitions, axioms, proofs, open claims, counterexamples and computational results remain in their source documents and versioned registries.

## Access gap

The portal exposes curated sections and selected source documents, but it does not provide one unified search/navigation layer over the full corpus. Users must often navigate through the documentation index or know the name of the target document/registry.

## Required navigation

1. Add a static, offline-capable search index over maintained documentation, claim IDs, theorem IDs, research domains, formalization artifacts and computational evidence.
2. Add filters for domain, artifact type and epistemic status (definition, theorem, proof pending review, open hypothesis, counterexample, computational check, formalization status).
3. Every result must link to the canonical source file and preserve its version/provenance.
4. Provide explicit "read source", "inspect dependency graph" and "view computational evidence" routes where those artifacts exist.
5. Keep mathematical content read-only. The portal must not edit claims, infer proof status from a passing test or imply that search results certify correctness.

## Acceptance

- Every indexed result resolves to a canonical source or is labelled as a non-canonical navigation aid.
- Search works offline without a SPA framework, analytics beacon or backend.
- Keyboard navigation, visible focus, reduced motion and 200% zoom remain supported.
- Epistemic status remains distinct from implementation/test status.
