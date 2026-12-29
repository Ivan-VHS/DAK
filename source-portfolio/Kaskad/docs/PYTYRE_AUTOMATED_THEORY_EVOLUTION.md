## Purpose

Establish a single, incremental, reviewable automation pipeline for improving mathematical theories in Kaskad. The only permitted implementation stacks are the existing **Pytyliki native codebase** and **Reaper (.rpr)**. This document is an architecture and migration contract; it does not claim that the engine or language migration is already implemented.

## Non-negotiable boundaries

- Pytyliki owns bounded native corpus inspection, deterministic indexing, exact computational evidence, finite-model checks, and measured performance data.
- Reaper owns the typed theory model, semantic analysis, dependency graph, research rules, proof-obligation generation, candidate ranking, orchestration, and reviewable patch proposals.
- The integration is local-first, offline-first, deterministic by default, bounded, read-only by default, and explicit about every file mutation.
- No Python, JavaScript/Node, Rust, C++, Java, shell program, or other application/runtime language may implement or execute theory-pipeline logic. JSON/YAML/TOML and schemas are data/configuration formats, not alternative execution languages.
- The documented Pytyliki native core is implemented in C11; this is treated as the Pytyliki codebase's existing native implementation, not authorization to introduce another application stack.
- Reaper's Python reference runtime is not an acceptable production execution dependency for this pipeline. Reaper-native execution must cover the required language subset before activation.
- A generated proposal may be committed only to an isolated branch and must pass the same checks as a human-authored proposal. It must never write directly to `main`, silently rewrite theory sources, or auto-promote scientific claim status.

## Current repository baseline

The current Kaskad mainline contains Python reference implementation and tests under `src/kaskad_k3` and `tests`, several JavaScript validators under `scripts/*.mjs`, a shell structure verifier, and GitHub workflows that invoke Python and Node. The Reaper language repository documents a Python reference runtime and a partial scalar native AOT path. These are migration facts, not evidence that the new two-project-only execution contract is already satisfied.

## Responsibility split

### Pytyliki — native evidence engine

1. Read repository snapshots without changing source files.
2. Build a content-addressed index of documents, claim records, schemas, examples, reference vectors, and provenance.
3. Extract deterministic structural facts: file identity, stable spans, section structure, references, declared symbols, and changed ranges.
4. Execute exact integer/rational computations and bounded finite-model enumeration where the declared mathematical domain permits it.
5. Run reference-vector, boundary, differential, property, and regression checks.
6. Emit a versioned evidence envelope with input hashes, tool/build identity, limits, exact outputs, failure witnesses, and elapsed/resource measurements.
7. Never decide that an unproved universal statement is true merely because all finite samples passed.

Pytyliki is the evidence and throughput layer; it is not the final authority on proof validity.

### Reaper — theory intelligence and orchestration

1. Parse and represent theory material using source-located typed nodes.
2. Maintain typed records for objects, definitions, axioms, assumptions, claims, domains, codomains, quantifiers, proof steps, dependencies, counterexamples, and evidence.
3. Build the claim dependency DAG and detect missing nodes, cycles, orphan proofs, invalid references, duplicate claims, incompatible signatures, and stale dependent documents.
4. Generate explicit proof obligations from each theorem's scope and declared dependencies.
5. Generate candidate improvements: missing assumptions, stronger/weaker formulations, counterexample searches, alternative lemmas, classical crosswalks, model specializations, and documentation repairs.
6. Rank candidates using declared value, expected verification cost, dependency centrality, risk, novelty-within-corpus, and expected regression surface. Scores prioritize work; they never constitute mathematical evidence.
7. Produce minimal, source-mapped patch proposals and a complete audit trail.
8. Coordinate Pytyliki evidence jobs through a versioned, capability-limited native interface.

Reaper is the semantic decision and workflow layer; it may not relabel evidence or claim mathematical proof without the required proof record.

## Canonical theory data model

Every item must have a stable ID, source span, source checksum, theory/version identity, and explicit status. The minimum typed entities are:

- `TheorySnapshot`: repository revision, selected scope, canonical documents, and input hashes.
- `SourceNode`: document path, heading/section identity, source span, and normalized structural form.
- `Claim`: stable claim ID, kind, statement, quantifiers, domain, codomain, assumptions, dependencies, source, and evidence status.
- `ProofObligation`: obligation ID, target claim, required lemma/definition, acceptance predicate, and unresolved state.
- `CounterexampleCandidate`: rejected claim, exact witness, model/domain, and reproducibility envelope.
- `EvidenceRecord`: evidence kind, exact/finite/approximate classification, toolchain identity, input/output hashes, limits, and result.
- `PatchProposal`: changed paths, minimal diff, rationale, affected claims, proof obligations, compatibility report, and rollback reference.
- `AuditEvent`: immutable event identity, actor/engine version, action, inputs, outputs, and decision.

The current repository status vocabulary remains authoritative. CI success, finite enumeration, benchmark success, or a generated proof sketch must not be converted into independent-review status.

## Improvement pipeline

1. **Snapshot:** freeze the base revision; compute content hashes and a bounded manifest.
2. **Incremental index:** inspect only changed files and affected dependency neighborhoods; reuse cache entries only when the content hash, validator version, and interface version match.
3. **Parse and type:** create source-mapped structural and semantic nodes. Reject ambiguous source locations and unknown type coercions.
4. **Reconcile:** compare claims, notation, signatures, status vocabulary, references, theorem numbering, and required contract fields.
5. **Graph audit:** validate dependency existence, acyclicity, reachability, orphan claims, affected downstream nodes, and duplicate/near-duplicate candidates.
6. **Research queue:** identify the highest-value unresolved proof obligations, counterexample searches, missing boundary cases, and classical crosswalk gaps.
7. **Candidate generation:** generate multiple small, independently reviewable alternatives rather than one broad rewrite.
8. **Evidence:** dispatch bounded exact and finite checks to Pytyliki; record the exact scope and never extrapolate finite results to universal truth.
9. **Reaper verification:** type-check the candidate theory IR, re-evaluate rule preconditions, verify proof-reference structure, and check status transitions.
10. **Regression:** rerun the changed scope, all invalidated dependants, and the canonical K3 invariants.
11. **Proposal:** produce a branch/PR-ready patch, machine-readable report, audit trail, and unresolved-review checklist.
12. **Human gate:** independent mathematical review remains separate from automated checks. Only an authorized reviewer may record that review.

## Throughput strategy

- **Fast lane (per change):** changed-file scan, source-map validation, touched-claim checks, dependency-neighborhood validation, and focused exact vectors.
- **Deep lane (scheduled or on demand):** full claim registry, complete dependency DAG, cross-document synchronization, bounded counterexample campaigns, all regression vectors, and performance baselines.
- **Parallelize by independent dependency components**, not by arbitrary file count. Preserve deterministic result ordering and stable worker allocation.
- **Content-addressed caching:** key each result by input hash, semantic rule-set version, Pytyliki build identity, Reaper compiler/IR version, and ABI version.
- **Incremental invalidation:** when a claim or definition changes, invalidate only its downstream closure plus global invariants; do not trust stale caches.
- **Early rejection:** run cheap structural and type gates before expensive finite-model campaigns.
- **Bound every job:** memory, steps, wall time, enumeration cardinality, recursion depth, input size, and output size.
- **Measure actual throughput:** report cold/warm time, cache hit rate, claims checked, obligations resolved, counterexamples found, resource use, and false-positive/false-negative review outcomes. Do not claim a speedup without a recorded baseline.

## Correctness and epistemic gates

- A theorem must declare exact quantifiers, domain, codomain, assumptions, dependencies, and a proof reference.
- A definition must have a signature/semantics and examples plus boundary cases.
- An algorithm must have an invariant and termination argument.
- A finite exhaustive check is valid only for its explicitly enumerated finite model.
- A counterexample must identify the exact statement it refutes and carry a reproducible witness.
- A candidate transformation must preserve K3's base invariants unless a separately reviewed compatibility change explicitly changes them: radix 1000, coefficients 0..999, separator `k`, positional weights, explicit zero positions, and canonicalization semantics.
- Automated checks do not constitute mathematical peer review, novelty review, or external scientific recognition.
- Failed or incomplete evidence stays visible; the pipeline must not hide failures by broadening scope, changing seeds, or silently weakening acceptance rules.

## Native-only migration gates

The current Reaper AOT route emits C17 source and invokes a host C compiler. That generated-C route is also excluded from the production theory pipeline: Reaper must execute its required subset through its own bytecode/VM or a direct native backend, without translating pipeline logic into a third implementation language.

Activation is blocked until all production jobs that touch theory-pipeline logic can run without Python, Node/JavaScript, or shell scripts:

1. Reaper has a native execution path for the required typed collections, module boundaries, deterministic iteration, source spans, exact arithmetic, diagnostics, bounded file capabilities, and versioned serialization.
2. Reaper-native tests cover interpreter/VM/native equivalence for the entire pipeline subset. The Python reference runtime may remain a temporary development oracle outside the production path, but must not be invoked by the Kaskad pipeline.
3. Pytyliki exposes a documented, versioned, explicit native interface for scanning, indexing, exact checks, and evidence serialization.
4. The integration contract rejects unknown ABI versions, unbounded requests, implicit library discovery, hidden network calls, and write-capable evidence jobs.
5. Kaskad's existing Python, Node, and shell validators are replaced one gate at a time by equivalent Pytyliki/Reaper-native checks. A gate is retired only after parity fixtures pass on both old and new implementations.
6. Required GitHub Actions jobs invoke only the approved native artifacts and data/configuration formats; workflows do not embed alternative-language scripts.

## Delivery sequence

- **P0 — Runtime truth:** establish the native-only policy and a migration inventory for every current executable entry point.
- **P0 — Reaper runtime:** implement the native subset required by theory IR, graph analysis, proof obligations, deterministic collections, bounded I/O, and report generation.
- **P0 — Pytyliki evidence API:** publish the versioned read-only API and exact evidence envelope.
- **P1 — Kaskad adapters:** map existing claim registry, project contract, quality contracts, source documents, and reference vectors to the canonical typed model.
- **P1 — Incremental engine:** cache, invalidation, parallel dependency components, fast/deep lanes, and candidate ranking.
- **P1 — Proposal automation:** generate minimal PR-ready diffs with audit records; no direct main writes.
- **P2 — Full research campaigns:** bounded counterexample search, finite model synthesis, proof-obligation prioritization, and longitudinal quality metrics.

## Acceptance criteria

The system is considered activated only when:

- the same input revision produces byte-for-byte deterministic manifests and evidence envelopes;
- a changed claim invalidates every and only required downstream checks;
- injected duplicate IDs, missing dependencies, cycles, invalid theorem scope, stale source references, and forbidden status upgrades are rejected;
- exact reference vectors and K3 zero-position invariants remain unchanged;
- bounded finite checks report their complete model boundaries;
- a failed verification produces no mergeable patch proposal;
- Reaper pipeline jobs do not invoke Python or another external language runtime;
- Pytyliki evidence is reproducible and carries provenance and resource limits;
- improvements are emitted as reviewable PRs and require human approval;
- measured performance is compared against a named baseline.

## Status

Architecture proposal and migration contract only. No Reaper-native migration, Pytyliki theory API, production workflow, or speedup is claimed by this document.