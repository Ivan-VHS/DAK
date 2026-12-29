# PytyRe ecosystem — six-repository automated theory evolution roadmap

**Status:** coordinated implementation plan; runtime activation is pending  
**Canonical tracker:** [Kaskad issue #110](https://github.com/Ivan-VHS/Kaskad/issues/110)  
**Edition:** 1.0.0  
**Implementation languages:** Pytyliki and Reaper only

## 1. Objective

Implement one continuous system that discovers, analyses, validates, improves and coordinates mathematical/theory-related changes across the six Ivan-VHS repositories. All executable logic for this system is implemented in Pytyliki or Reaper. Other repositories contribute typed, versioned domain contracts and evidence; they do not introduce separate automation languages or competing theory engines.

The system must support incremental analysis, full-corpus audits, proof-obligation generation, bounded exact and finite verification, source-mapped candidate generation, cross-repository dependency analysis, reviewable pull requests and guarded GitHub native auto-merge.

This plan does not claim that the runtime or automatic merge pipeline is already implemented.

## 2. Six-repository responsibility map

| Repository | Canonical responsibility | Contribution to the theory engine |
|---|---|---|
| `Ivan-VHS/Kaskad` | Canonical theory corpus, K3 definitions, claims, proofs, evidence statuses, crosswalks and research record | Source-of-truth registry; accepts theory changes only through source-mapped reviewable proposals |
| `Ivan-VHS/Pytyliki` | Bounded native computation and evidence | Immutable corpus snapshots, source indexing, spans, exact integer/rational kernels, finite-model enumeration, reference vectors, counterexample witnesses and resource measurements |
| `Ivan-VHS/Reaper` | Sole theory-semantic and orchestration language | Canonical typed Theory IR, claim/proof graph, transformation rules, proof obligations, candidate ranking, audit and PR proposal orchestration |
| `Ivan-VHS/DAK` | Operating-system/platform models and invariants | Typed system contracts, resource/ABI/driver/platform invariants and DAK-specific mathematical models; no second theory engine |
| `Ivan-VHS/OPlague` | Read-only device, driver and diagnostic evidence | Versioned device snapshots, source provenance, compatibility graphs, hardware evidence and bounded measurements |
| `Ivan-VHS/VentuSample` | Signal/audio/DSP mathematical models and measured sample evidence | Typed sample metadata, deterministic signal/DSP evidence, spectral/temporal measures, provenance and model boundaries |

Kaskad remains the mathematical source of truth. Pytyliki supplies reproducible evidence, not theorem approval. Reaper coordinates semantics and candidate changes, not scientific truth by itself. DAK, OPlague and VentuSample contribute domain data and contracts without promoting measurements to universal claims.

## 3. Existing work to reuse and reconcile

Do not create competing implementations where repository work already exists.

### Kaskad
- `docs/VYUNENKO_ECOSYSTEM_SYNC.v1.json` — current project synchronization record.
- `docs/K3_CLAIM_REGISTRY.json` — canonical claim/status registry.
- `docs/PYTYLIKI_TO_K3_MATHEMATICAL_FOUNDATION.md` and `docs/REAPER_K3_INTEGRATION.md` — existing mathematical crosswalks.
- `docs/OPLAGUE_TO_K3_CROSSWALK.md`, DAK K3 alignment and VentuSample audio bridge — domain-specific source maps.
- `docs/PYTYRE_AUTOMATED_THEORY_EVOLUTION.md` — native-only core architecture.

### Pytyliki
- PR #311 — bounded mathematical research workbench and exact math kernels.
- PR #308 — existing reciprocal PytyRe contract and native ABI work.
- PR #318 — theory evidence engine contract.
- Issue #319 — implement read-only theory evidence API v1.

### Reaper
- PR #426 — mathematical research contracts and Reaper source examples; reconcile any reference-runtime helper to the Reaper-native production path before activation.
- PR #424 — existing reciprocal PytyRe contract and ABI tests; align this bridge to the theory-evidence contract.
- PR #431 — native importer/backend qualification; generated-C AOT must not become the theory pipeline execution route.
- PR #434 — native theory runtime architecture.
- Issue #435 — implement the Reaper-native runtime subset.

### VentuSample
- PR #192 — offline Reaper neural/audio contract.
- PR #193 — Pytyliki-origin evidence and provenance.
- Kaskad Part XXVI / audio bridge — canonical mathematical relationship.

### OPlague
- PR #234 — read-only Pytyliki structural evidence.
- PR #233 — read-only Reaper device evidence policy.
- Kaskad OPlague K3 model and crosswalk — canonical model mapping.

### DAK
- PR #232 — Reaper contracts for the registered DAK application suite.
- PR #233 — science-driven runtime invariants.
- Kaskad DAK K3 alignment and mathematical inventory — canonical model mapping.

All these PRs remain individually reviewable. A related PR is not assumed complete merely because it exists or has a mergeable diff.

## 4. Seven implementation stages and dependencies

### Stage 1 — Reaper native runtime without Python dependency (P0)

Deliver an executable Reaper-owned path for the subset used by the theory pipeline. Required capabilities: deterministic collections, typed records, module boundaries, versioned serialization, source spans/maps, exact arithmetic, bounded file capabilities, stable diagnostics, deterministic DAG operations and resource limits.

The production path must not invoke Reaper's Python reference runtime, Node/JavaScript, shell scripts, Rust, C++ or another application-language runtime. Reaper-generated C17 and a host C compiler are also excluded from the theory pipeline. Use Reaper-owned bytecode/VM execution or a direct native Reaper backend.

The Python reference runtime may remain a temporary development oracle outside production jobs only until semantic parity is established.

**Exit gate:** native execution matches the established semantics for the entire declared pipeline subset; deterministic, differential, negative, boundary, resource-limit and source-map tests pass.

### Stage 2 — Pytyliki Theory Evidence API v1 (P0)

Implement immutable snapshots, bounded source scanning, stable spans, content hashes, incremental indexing, exact integer/rational checks, finite-model checks, reference vectors, counterexample witnesses, deterministic partitions and reproducible evidence envelopes.

The API is explicit, versioned, read-only and resource-limited. It does not write source files, create branches, mutate Git, access the network or assign theorem status.

**Exit gate:** identical input snapshots produce byte-identical evidence; invalid ABI versions, path escapes, malformed records and over-budget jobs fail with stable diagnostics.

### Stage 3 — Canonical typed Theory IR (P1; depends on 1 and 2)

Define one versioned IR, owned by Reaper, with stable IDs and source provenance. Required nodes: Theory, Snapshot, SourceNode, Symbol, Definition, Axiom, Assumption, Claim, Quantifier, Domain, Codomain, ProofStep, ProofObligation, Dependency, Counterexample, EvidenceRecord, StatusTransition and PatchProposal.

The IR preserves distinctions between syntax, semantic value, model interpretation, finite evidence, proof record and independent review. K3 base radix 1000, coefficient range 0..999, separator `k`, positional weights and explicit zero groups are protected invariants.

**Exit gate:** parse/serialize round trips are deterministic and versioned; schema and semantic validation reject invalid or ambiguous nodes; source maps survive every supported transformation.

### Stage 4 — Incremental claim and proof dependency graph (P1; depends on 3)

Build a deterministic dependency DAG over claims, definitions, axioms, source sections, proof steps, evidence and downstream repository contracts. Support cycle witnesses, missing dependencies, duplicate identities, orphan proofs, stale references, reverse dependencies, impacted closure and content-hash cache invalidation.

**Exit gate:** modifying one node invalidates every required dependent check and no unrelated cached check; injected cycles and broken references are detected with reproducible paths.

### Stage 5 — Automatic improvement generation and verification (P1; depends on 2–4)

Generate bounded, ranked candidates: missing assumptions, stronger/weaker statements, alternative lemmas, counterexample searches, boundary cases, classical crosswalks, model specializations and documentation/contract repairs.

Each candidate includes a rule ID/version, preconditions, scope, preserved invariants, generated proof obligations, Pytyliki evidence requests, affected repositories, minimal source-mapped patch, regression plan and rollback reference.

Automated tests never upgrade an open hypothesis to theorem, finite check to universal proof, or machine status to independent review. Human mathematical review remains explicit.

**Exit gate:** failed evidence produces no mergeable candidate; each proposal is reproducible and carries complete evidence and audit trail.

### Stage 6 — Cross-repository PR preparation and guarded auto-merge (P2; depends on all previous stages)

Reaper coordinates repository dependency plans. Pytyliki supplies exact evidence. The engine creates isolated branches and one reviewable PR per affected repository, with cross-links to the same change-set identity and dependency edges.

Merge dependencies in topological order. Independent repositories may validate in parallel; dependent PRs wait until their upstream contracts are merged and the corresponding base revision is revalidated.

Use GitHub native auto-merge only for same-repository, non-draft PRs targeting the intended protected branch, after:
- every required workflow and status check succeeds on the exact current head SHA;
- the head SHA, base branch and repository identity are revalidated immediately before enabling auto-merge;
- all required independent review approvals exist and review threads are resolved;
- all upstream PR dependencies are merged and the target branch is current;
- no conflict, failed check, stale review or unresolved scientific evidence remains.

Never bypass protection, auto-merge an unreviewed scientific theorem claim, merge a stale commit, or force-update main. Use sequential squash merges for dependent changes. Keep an auditable cross-repository merge ledger. If GitHub settings or required checks are unavailable, stop and report the blocker rather than bypassing it.

### Stage 7 — Sequential migration of legacy checks (P0/P1, parallel inventory; retirement after parity)

Inventory every executable validation entry point in all six repositories: validators, tests, source scanners, format/contract checks, workflows, release gates and auto-merge gates.

Move theory-pipeline and repository-governance validation logic to Reaper and Pytyliki. Keep YAML as workflow configuration and JSON/schema files as data. No Python, JavaScript/Node, shell, Rust, C++ or other language may implement the theory pipeline or its verification logic. Existing product implementation languages are not reclassified as theory-engine languages; domain repositories expose typed data/evidence contracts to Reaper/Pytyliki.

Replace one gate at a time:
1. capture the legacy gate's accepted and rejected fixtures;
2. implement equivalent Reaper/Pytyliki behavior;
3. run old/new differential comparison during migration only;
4. require parity over positive, negative, boundary and failure cases;
5. switch required CI to the new native gate;
6. retire the legacy executable only after the new gate is required and green.

Do not delete old checks before parity, and do not use legacy-language validators as permanent production fallbacks.

## 5. Cross-repository change-set contract

Every coordinated proposal carries:
- one stable change-set ID and base revision per repository;
- source and artifact checksums;
- affected theory/claim IDs and affected repository contracts;
- dependency edges and merge order;
- exact Pytyliki evidence envelope references;
- Reaper IR/rule-set versions;
- generated PR URLs and head SHAs;
- required CI/review state and merge result;
- rollback reference and immutable audit events.

Repository-specific payloads remain domain-scoped. Audio measurements from VentuSample, device observations from OPlague, and platform invariants from DAK are not converted into mathematical theorems without separately stated premises and proofs.

## 6. Current auto-merge and CI migration finding

The current verified-auto-merge workflows in the principal language repositories still invoke legacy runtimes and scripts. In all six inspected repositories, the active all-branches ruleset has an empty rules array and permits repository-role bypass. Mainline auto-merge rulesets are disabled in Pytyliki, Reaper, VentuSample and DAK; no separate mainline auto-merge ruleset was present in the inspected OPlague or Kaskad lists. Branch-protection endpoint reads were unavailable to this integration, so verify any separate protection layer in repository settings rather than inferring it. This is not the desired final protection model.

Before ecosystem-wide auto-merge activation, replace legacy validation and auto-merge logic with the native Reaper/Pytyliki gate and establish an enforced mainline ruleset with required status checks, review requirements, resolved threads, stale-head rejection and no unrestricted bypass.

## 7. Operating modes and performance

- **Per-PR fast lane:** changed-file scan, touched-claim type checks, impacted DAG closure, exact vectors and local regression.
- **Full-corpus deep lane:** complete IR, dependency DAG, claim registry, crosswalk synchronization, bounded finite-model campaigns and long-run benchmarks.
- **Domain lane:** DAK, OPlague and VentuSample provide only the relevant typed contract/evidence snapshots.
- **Parallelism:** partition independent DAG components with stable task ordering and bounded worker/resource budgets.
- **Caching:** content-addressed by source hash, IR version, rule-set version, Pytyliki API/build identity, Reaper compiler/runtime identity and evidence schema version.
- **Measurements:** record cold/warm duration, cache-hit rate, nodes/claims/obligations processed, finite carrier sizes, memory/step budget, failures and counterexamples. Never claim a speedup without a measured baseline.

## 8. Current implementation status

- Stage 1: architecture defined; runtime implementation and parity not complete.
- Stage 2: API contract defined; API implementation and conformance not complete.
- Stage 3: IR design outlined; canonical schema and runtime implementation not complete.
- Stage 4: design specified; incremental DAG implementation not complete.
- Stage 5: workflow specified; candidate generation and end-to-end verification not complete.
- Stage 6: governance specified; coordinated PR generation and native auto-merge not enabled for this engine.
- Stage 7: migration strategy defined; legacy validators and workflows remain in place pending parity.

No production activation, universal proof automation or measured acceleration is claimed.


## 9. Implementation issue tracker

### Runtime and semantics
- Reaper native runtime: [Reaper #435](https://github.com/Ivan-VHS/Reaper/issues/435)
- Pytyliki evidence API: [Pytyliki #319](https://github.com/Ivan-VHS/Pytyliki/issues/319)
- Theory IR: [Reaper #436](https://github.com/Ivan-VHS/Reaper/issues/436)
- Claim/proof DAG: [Reaper #437](https://github.com/Ivan-VHS/Reaper/issues/437)
- Improvement generation and PR coordinator: [Reaper #438](https://github.com/Ivan-VHS/Reaper/issues/438)
- Cross-repository auto-merge controller: [Kaskad #114](https://github.com/Ivan-VHS/Kaskad/issues/114)

### Legacy-check migration and domain evidence
- Kaskad validators: [Kaskad #113](https://github.com/Ivan-VHS/Kaskad/issues/113)
- Pytyliki checks: [Pytyliki #320](https://github.com/Ivan-VHS/Pytyliki/issues/320)
- Reaper checks: [Reaper #439](https://github.com/Ivan-VHS/Reaper/issues/439)
- DAK invariants: [DAK #242](https://github.com/Ivan-VHS/DAK/issues/242)
- OPlague evidence: [OPlague #241](https://github.com/Ivan-VHS/OPlague/issues/241)
- VentuSample signal/DSP evidence: [VentuSample #199](https://github.com/Ivan-VHS/VentuSample/issues/199)

The central dependency and status ledger is [Kaskad #110](https://github.com/Ivan-VHS/Kaskad/issues/110).