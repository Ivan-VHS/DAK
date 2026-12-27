# Kaskad ecosystem capability exports

**Status:** proposal and integration contract; not a claim that downstream implementations already exist.

## Purpose

Make the Kaskad research corpus useful across the Ivan-VHS ecosystem without copying its theories into unrelated repositories. Kaskad remains the canonical source for mathematical definitions, claim status, proof references, counterexamples and research provenance. Each peer implements only domain-relevant capabilities and records a versioned bridge back to a precise Kaskad source.

## Exportable capability families

| Family | Canonical Kaskad material | Safe downstream use |
|---|---|---|
| Typed mathematical objects | definitions, domains, codomains, signatures, dimensions and assumptions | typed input/output contracts and validation |
| Claim and evidence graph | claim registry, dependency graph, proof/evidence status, provenance | traceable diagnostics, build evidence and reports |
| Exact arithmetic | K3 positional semantics, canonical vectors, balance/carry/borrow invariants | reference vectors and bounded arithmetic checks where the domain matches |
| Counterexample discipline | counterexamples, boundary cases and explicit non-claims | negative tests, invalid-state fixtures and guardrails |
| Structural correspondences | classical crosswalks, CRT and independently scoped theories | explicitly mapped domain models; never implicit equivalence |
| Reproducibility | deterministic vectors, finite checks, source revisions and validation procedures | repeatable test fixtures and machine-readable evidence |

## Peer-specific bridges

- **DAK:** typed contracts for subsystem invariants, resource bounds, boot-stage evidence and policy/enforcement separation.
- **Reaper:** typed mathematical IR metadata, exact constant evaluation, source spans, proof obligations and deterministic diagnostics.
- **Pytyliki:** exact reference calculations, numerical-domain declarations, overflow/bounds cases and benchmark provenance.
- **VentuSample:** deterministic DSP parameter domains, signal invariants, numerical tolerances and render provenance.
- **OPlague:** evidence provenance, metric domains, candidate-vs-conclusion separation, uncertainty and counterexample fixtures.

## Bridge envelope

A peer bridge should be versioned and include:

- `schema`, `bridge_id`, `bridge_version`, `producer`, `consumer`;
- canonical Kaskad source paths and immutable source revision;
- object/claim identifiers where available;
- mapping kind: `direct`, `representation`, `conditional`, `computational`, `methodological`, `independent` or `not_applicable`;
- source and target types, domains, assumptions and explicit conversion rules;
- preserved and non-preserved properties;
- evidence references, validation result, timestamp and tool versions;
- status: `proposed`, `validated`, `rejected`, `superseded`.

A bridge is not proof of a mathematical theorem. A passing schema or test validates only the encoded contract and tested scope.

## Governance and integrity rules

1. Keep Kaskad's canonical theories and axioms in Kaskad.
2. Never infer a mathematical transfer from similar names or visual resemblance.
3. Preserve independent theories and incompatible models as separate typed domains.
4. Preserve attribution and license notices; do not copy third-party material without rights.
5. Do not upgrade claim status from tests, generated reports or integration success.
6. Pin source revisions; detect stale bridges and fail closed on unknown schema versions.
7. Keep counterexamples and rejected mappings as first-class evidence.
8. Every implementation claim must point to code and tests in the consuming repository.

## Delivery sequence

1. Approve peer mappings and bridge schemas.
2. Add one isolated implementation PR per capability in each peer.
3. Add contract and CI validation only after a consumer exists.
4. Publish compatibility matrices from actual validation results.
5. Re-audit Kaskad's own registries, schemas and governance using the same rules.

## Acceptance criteria

- Every peer mapping has an explicit rationale and typed boundary.
- No peer duplicates Kaskad's canonical theory text.
- Unknown, stale or incompatible bridge versions are rejected.
- Evidence links identify exact source revisions.
- Tests distinguish mathematical proof, finite computation, software validation and empirical observation.
- Unsupported and not-applicable mappings remain explicit rather than being silently omitted.
