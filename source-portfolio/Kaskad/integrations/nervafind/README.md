# NervaFind integration profile — Kaskad

**Profile version:** 1  
**Integration state:** repository-side search guidance; no runtime adapter  
**Product boundary:** NervaFind provides literal local discovery. It is not a theorem prover, mathematical reviewer, claim-status authority or semantic ranking engine.

## Purpose

Make the Kaskad research corpus searchable by title, path, identifier, metadata and indexed text while preserving Kaskad as the canonical source for definitions, claims, proof references, counterexamples and research provenance.

## Recommended index scope

- `docs/` — foundational definitions, theory, claim registries and research standards.
- `research/` and `formal/` — selected research material and formal artifacts.
- `src/` and `tests/` — reference implementation and finite conformance evidence.
- `schemas/` and `federation/` — machine-readable contracts and explicit cross-repository mappings.
- `book/` and `site/` — reader-facing material when duplicate search hits are acceptable.

Prefer Markdown, JSON, Python, CSV/TSV, text logs and supported source/configuration formats. Exclude generated site output, caches, build artifacts and duplicate publication copies where they add noise.

## Useful queries

```text
name:K3_CLAIM_REGISTRY
ext:md content:"assumptions"
ext:json content:"claim_id"
path:"docs/08-computational-evidence" content:"validation"
ext:py content:"serialize_k3"
```

## Epistemic safeguards

- Search ranking must remain exact and explainable; do not add semantic/AI ranking or inferred mathematical relationships.
- A result snippet is a locator, not a proof and not a new authoritative statement.
- Tests and finite computational results validate only the tested cases. They do not upgrade a hypothesis to a theorem or substitute for proof review.
- Preserve claim identifiers, source paths, revision and evidence status when a file is used outside Kaskad.
- Refresh stale results before citing or reusing a source; never represent an old indexed snippet as the current canonical statement.

## Dependency rule

Kaskad remains independent of NervaFind and continues to own mathematical semantics and proof/evidence status. NervaFind only searches selected local files and does not import, rewrite, merge or reinterpret the research corpus.
