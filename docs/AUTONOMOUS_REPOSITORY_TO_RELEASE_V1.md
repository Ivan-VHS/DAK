# Autonomous Repository-to-Release Standard

**Document ID:** IVHS-ARE-001 · **Version:** 1.0.0 · **Owner:** Ivan‑VHS  
**Status:** Proposed canonical engineering policy

## 1. Purpose

This standard defines the intended engineering meaning of “implement at backend level” and the governed target “zero-touch repository-to-release” for the Ivan‑VHS ecosystem. It complements the existing Backend Engineering Standard, unified project contracts, Project Maturity Ladder, automation roadmaps, CI workflows and DAK ecosystem release governance. It must reuse those authoritative mechanisms rather than create duplicate validators or competing status systems.

The complete expanded specification is supplied separately as `AUTONOMOUS_REPOSITORY_TO_RELEASE_V1.md` in the current delivery.

## 2. Normative definitions

**Backend implementation** means that the capability is executed by the internal component that owns its behavior: domain core, application service, native library, compiler, runtime, local service, OS subsystem, persistence adapter, device adapter or equivalent. It is not enough to add a UI control, API route, configuration key, mock, hard-coded response, generated declaration or documentation entry. The actual operation must be reachable, handle real inputs and dependencies, enforce domain invariants, produce an inspectable result, handle errors and cleanup, and be independently verified.

Backend is a responsibility boundary, not a deployment topology. It does not automatically mean HTTP, cloud hosting, a database, a message broker or a permanent daemon. An offline desktop application can have an internal processing backend. A research repository can have computational verification tools without requiring an application backend.

**Zero-touch repository-to-release (ZTR2R)** means zero routine manual handoffs after the product contract, owner policy, permissions, credentials and execution environment have been configured. Analysis, architecture, implementation, tests, repair, documentation, packaging and provenance still execute. “Zero steps” does not mean zero engineering work or zero approvals.

A genuinely empty repository cannot reveal its product requirements. Missing product intent, license decisions, platform targets, signing credentials or external permissions must become explicit blockers, not invented defaults.

## 3. Required lifecycle

The orchestrator maintains an explicit, durable state machine:

`DISCOVERED → INTAKE_REQUIRED / CONTRACTED → AUDITED → PLANNED → IMPLEMENTING → INTEGRATING → VERIFYING → CANDIDATE → APPROVAL_REQUIRED / RELEASED`

Any state may transition to `BLOCKED` with a typed reason. Failed candidates may transition to `REPAIRING` and re-enter verification within bounded budgets. A release may transition to `ROLLED_BACK` only with rollback evidence.

Every transition records repository identity, exact source SHA, operation ID, actor, policy/contract version, timestamps, evidence, warnings, blockers and artifact hashes. A workflow accepted for execution is not a completed operation; a successful build is not automatically a releasable product.

## 4. Control-plane responsibilities

The system is divided into explicit responsibilities:

1. **Event ingress** authenticates and deduplicates repository, pull-request, issue, schedule and release events.
2. **Repository registry** records owner, product archetype, permissions, policy and credentials references.
3. **Contract registry** stores accepted product requirements, interfaces, safety boundaries, platforms and release gates.
4. **Discovery engine** inspects source, manifests, history, workflows, dependencies, tests, contracts and security policy at an exact commit.
5. **Planner** produces a contract-based DAG with ownership, dependencies, acceptance criteria and bounded execution budgets.
6. **Agent adapter** performs authorized source changes in an isolated workspace; it cannot approve or publish its own work.
7. **Build/verification workers** run deterministic build, unit, contract, integration, security, platform and hardware checks.
8. **Evidence store** retains immutable source references, workflow runs, logs, test summaries, provenance and artifact hashes.
9. **Release coordinator** checks mandatory gates, creates candidates and publishes only under the configured approval policy.
10. **Notifier** reports completed work and actionable blockers without exposing secrets.

Do not introduce an always-on cloud control plane, database, queue or cluster unless the product's measured durability and scale requirements need it. GitHub-native workflows and local tooling remain valid execution adapters.

## 5. Read-before-write and planning

Before changing source, the agent inspects the repository layout, manifests, code, tests, documentation, build entry points, CI, workflows, dependency graph, generated-code rules, public API/ABI, storage schemas, platform contracts, safety controls and git history. It identifies source-of-truth files, downstream consumers, ownership boundaries and concurrent changes.

A non-trivial task is decomposed into contract-defined work units. Each unit records owner, inputs, outputs, prerequisites, affected files, risk, acceptance criteria, verification command and rollback strategy. Independent units may run in parallel only when they do not contend for the same contract or source-of-truth file. The DAG must reject cycles and unresolved prerequisites.

Prefer a minimal, verified vertical slice over disconnected code volume or unnecessary frameworks. Preserve existing architecture and public compatibility unless a reviewed migration authorizes a change.

## 6. Backend acceptance contract

For each applicable capability, identify:

- domain entities, invariants, policies and state transitions;
- typed inputs/outputs, ranges, units, error codes and versioning;
- authorization, resource ownership and dependency boundaries;
- concurrency, idempotency, cancellation, deadlines and limits;
- persistence, transaction and migration semantics, if applicable;
- real adapters and runtime execution path;
- observability, diagnostics, recovery and cleanup;
- unit, contract, integration, fault and platform verification.

The capability is `implemented` only when executable source and focused tests support the exact claim. Use `partial`, `planned`, `not_applicable` or `not_assessed` honestly. A profile validator verifies declarations and paths; it does not prove runtime behavior.

Production code must not substitute mocks, no-op functions, success constants or simulated devices for real behavior. Test doubles are explicitly marked and isolated to test/simulation contexts. A missing required dependency must fail clearly rather than return fabricated success.

## 7. Execution, repair and safety

Each agent run is bounded by maximum iterations, time, compute, files, dependency changes and command permissions. Failures are classified as source defect, test defect, environment outage, missing permission, policy violation, incompatible contract, platform gap, resource limit, nondeterminism or unknown. Only safe transient failures are retried automatically. Mutating operations require idempotency or reconciliation.

The system must never bypass protected branches, remove required checks, weaken security policy, expose secrets, or allow an authoring agent to self-approve. Untrusted pull requests receive no write token or production secrets. Changes are made on isolated branches and delivered as pull requests.

Destructive or irreversible operations—driver installation, firmware flashing, disk/partition changes, boot policy changes, privileged OS deployment, production data migration and production deployment—require separate explicit authorization, preflight evidence and recovery planning.

## 8. Candidate and release proof

A release candidate is bound to one immutable source commit and contains:
- version/tag and repository identity;
- build workflow, run ID, toolchain and target platform;
- artifact names and SHA-256 hashes;
- SBOM and provenance where applicable;
- unit/contract/integration/security/platform results;
- migrations, known limitations and support notes;
- rollback or supersession instructions.

Skipped, cancelled, unavailable and failed checks remain distinct from passed checks. A check on a different commit is not evidence for the current candidate. Stable publication, signing, app-store upload or production deployment occurs only when exact repository policy authorizes it. Otherwise the engine stops at `APPROVAL_REQUIRED`.

## 9. Existing Ivan‑VHS governance integration

The ZTR2R layer must consume existing evidence:
- Backend Engineering Standard and its twelve-domain evidence profiles;
- Unified Project Contracts and capability maps;
- Project Maturity Ladder and cumulative release evidence;
- Automation Roadmaps and safe-retry policies;
- each repository's canonical CI and security workflows;
- independent review gates;
- DAK ecosystem source-pin, dependency and release governance.

Do not run duplicate validators merely to create the appearance of more automation. Reuse existing build/test workflows and add narrowly scoped gates only when evidence is missing.

The current DAK `ivhs_release_orchestrator.py` is an evidence-first, read-only ecosystem governance tool. It catalogs repositories, dependencies, source pins and CI evidence; it does not currently generate code, build, install, deploy or publish peer products. Do not claim those capabilities until implemented and verified separately.

## 10. Repository-specific release lanes

| Repository | Release lane | Mandatory distinction |
|---|---|---|
| Pytyliki | Native C11 processor-systems workstation | CMake/CTest, bounded analysis, ABI and real interoperability evidence; no invented network service or write-capable device control |
| Reaper | Programming language, reference runtime and native C17 core | Language semantics, parser/VM, native conformance, ABI/FFI and cross-platform evidence |
| OPlague | Read-only hardware/driver evidence workbench | Bounded inspection, Rust/Python checks and provenance; driver installation or firmware mutation requires separate authorization |
| VentuSample | Offline C++20 audio/sample application | Deterministic DSP, bounded WAV import/export, presets, transaction rollback and native desktop builds; no fictional hosted or real-time backend |
| DAK / DAK ANTHEM ecosystem | OS foundations, native apps and cross-repository governance | Host UI is not kernel enforcement; image build is not usable OS proof; hardware/boot/install operations need target-specific evidence and approval |
| Kaskad | Mathematical research/evidence release | Proof status, exact vectors, independent tests, numeric contracts and reproducibility; do not force an application backend or equate computation with proof |

Kaskad's own contract defines mathematics as its permanent primary scope and explicitly excludes turning the repository into an OS, language, IDE, driver or general application product. Its automation must preserve that boundary.

## 11. Empty-repository behavior

An empty repository can be bootstrapped from an approved archetype with license/attribution policy, product contract, architecture record, source layout, dependency manifest, test harness, build entry point, CI, security policy, code ownership, release manifest and first milestone.

If product intent is missing, the result is `INTAKE_REQUIRED` with an explicit request for the minimum missing decisions. The system may propose options but cannot silently choose legal, security, privacy, data, product or deployment semantics. Once the brief and trust anchors exist, the rest of the routine lifecycle can be automated.

## 12. Acceptance criteria

The engine is accepted only after a controlled test proves that it can: detect an empty repository; refuse to invent a product brief; bootstrap an approved archetype; audit an exact source SHA before writes; validate contracts and safe paths; construct a cycle-free DAG; invoke an authorized agent with bounded scope; work on a branch; run authoritative checks; classify failures; perform bounded safe repair; invalidate stale evidence; create reproducible candidate artifacts; record hashes and provenance; block on missing approvals or secrets; recover from runner interruption; and provide a traceable final report.

A demonstration that only prints planned steps does not pass. A mock agent does not prove code-generation integration. A sandbox release does not prove production readiness.

## 13. Adoption policy

Each repository adds a local adoption record describing its archetype, release lane, authoritative contracts, existing workflows, build/test evidence, restricted operations and current blockers. Existing CI remains authoritative. Agent execution should start in audit-only or supervised mode; broader autonomy is enabled only after provider credentials, GitHub App permissions, isolation, independent verification and recovery tests are configured.

The governing principle is: **one authorized intent starts the process; the system performs routine engineering work; every claim is evidence-backed; missing intent or authority becomes a clear blocker; no stage is skipped, simulated or falsely marked complete.**
