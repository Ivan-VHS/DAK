# Reaper Backend Binding v1 — Kaskad

**Binding:** `RPR-FED-006` · **Adapter:** `kaskad.research`  
**Canonical contract:** [Reaper Backend Federation v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/REAPER_BACKEND_FEDERATION_V1.md)  
**Machine-readable binding:** `.architecture/reaper-backend-binding.v1.json`

## Scope boundary

Kaskad remains a mathematics-first research corpus. This binding is optional engineering support; it does not turn Kaskad into an application backend, operating system, programming language or general-purpose service.

Kaskad owns the canonical mathematical material: definitions, axioms, conjectures, theorem statements, proofs, counterexamples, citations, reference vectors and epistemic statuses. Reaper may provide typed record validation, local source indexing, deterministic report assembly and research workflow orchestration. Pytyliki may provide bounded exact arithmetic or finite numeric kernels under explicit contracts.

## Permitted integration

- Read and index versioned research records without changing their mathematical content.
- Validate record structure, identity, provenance and explicit claim dependencies.
- Execute a clearly scoped exact calculation or finite check when the task has a reproducible input and algorithm version.
- Assemble a report that distinguishes proof, finite exhaustive verification, computational observation and numerical approximation.
- Preserve source revision, algorithm version, seed, dataset checksum and exact reference vectors.

## Prohibited side effects

- Do not change a theorem, proof, axiom, definition, claim status, citation or research identity as a software-migration side effect.
- Do not treat passing tests or finite computation as a general proof.
- Do not add Python, JavaScript, shell or another third-language validator, generator, mandatory tool or runtime dependency.
- Do not introduce cloud synchronization or network transport as a default.

## Maturity

The binding is specified but its runtime integration is intentionally optional and not enabled. This keeps the federation honest: Kaskad can consume future Reaper/Pytyliki research-support tools without expanding its permanent project scope.
