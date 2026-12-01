# GitHub Ecosystem Monolithization Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans or superpowers:subagent-driven-development to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Turn the six-repository Ivan-VHS portfolio and its GitHub delivery surfaces into one coherent, intent-led engineering ecosystem while preserving each product's independent implementation and safety boundaries.

**Architecture:** DAK remains the canonical home for shared engineering standards. Product repositories own their domain-specific capabilities, contracts and tests; local adapters connect to common intent, documentation and governance conventions. A monolithic experience must not become a monolithic codebase.

**Tech Stack:** GitHub repositories, branches, pull requests, rulesets, GitHub Actions, Markdown documentation, existing project-contract and quality schemas, and the native toolchains already owned by each repository.

**Spec:** `docs/superpowers/specs/2026-12-01-github-ecosystem-monolithization-design.md`

## Global Constraints

- Never write directly to `main`; work on a dedicated branch and submit a small PR.
- One independently reviewable behavior, policy or documentation change per PR.
- Preserve all existing open PRs, branches, generated sources, fixtures and public contracts unless a dedicated migration explicitly changes them.
- Reaper remains the native language for DAK-owned implementation; do not introduce Python implementations or Python test runners for DAK OS code.
- Respect each repository's current implementation language, platform and domain boundaries.
- Kaskad is excluded from interface monolithization; shared GitHub safety and engineering governance may still apply.
- Keep local-first/offline-first and read-only-by-default behavior where the product contract requires it.
- Do not install drivers, alter firmware, mutate host devices or execute untrusted payloads.
- Do not claim an implementation status from a design document, issue, catalogue entry or workflow file alone.
- Auto-merge requires the exact current head SHA, complete mandatory CI, independent human approval, resolved review threads and a clean base relationship.
- Never remove or replace an existing workflow before proving what it checks and identifying its consumers.

## Review Focus

1. **Intent ambiguity:** two user goals that sound alike must route to one correctly scoped action, not a broad command with surprising effects.
2. **Partial failure:** a multi-step macro must expose completed steps, stop safely and define recovery or compensation.
3. **Permission drift:** a shortcut or alternate entry point must not bypass the canonical permission check.
4. **Stale evidence:** status labels, badges and release claims must not outlive the commit or artifact they describe.
5. **Product-boundary leakage:** shared navigation or automation must not turn a read-only inspector, offline audio engine or mathematical research corpus into another product.

---

## Workstreams

The program is deliberately decomposed. Each product change below becomes its own branch and PR; this master plan does not authorize a repository-wide batch rewrite.

### Task 1: Establish the shared design baseline

**Files:**
- Create: `docs/superpowers/specs/2026-12-01-github-ecosystem-monolithization-design.md`
- Create: `docs/superpowers/plans/2026-12-01-github-ecosystem-monolithization.md`
- Modify: `docs/SHARED_STANDARDS.md`

- [ ] Add the approved architecture document to the shared standards index.
- [ ] Preserve the existing UI/UX Codex, documentation standard and engineering directives as linked normative sources.
- [ ] Record the branch-protection/ruleset audit gap without claiming the repositories are protected.
- [ ] Verify the linked files and Markdown structure on the feature branch.
- [ ] Submit a documentation-only PR to DAK.

**Acceptance:** one canonical design and one navigable plan exist; the local product contracts remain authoritative.

### Task 2: Confirm GitHub governance and protect main

**Repositories:** Pytyliki, Reaper, OPlague, VentuSample, DAK and Kaskad.

**Relevant existing surfaces:** `.github/workflows/verified-auto-merge.yml`, `.github/auto-merge-omega-policy.v1.json`, repository rulesets and branch protection settings.

- [ ] Read the actual ruleset and branch-protection configuration for each repository using an administrative GitHub session.
- [ ] Replace empty/no-op protection with real main-branch requirements: pull request required, required status checks, current-head approval, stale approval dismissal or equivalent, resolved review threads and no force-push/deletion.
- [ ] Keep bypass actors empty or narrowly justified; do not grant permanent bypass to automation.
- [ ] Confirm required workflow names against the current Actions configuration; do not guess check names.
- [ ] Verify that a direct push and a PR with missing checks are rejected.
- [ ] Re-evaluate existing auto-merge policy only after the branch rules are effective.

**Acceptance:** each main branch has an evidenced, active protection policy, and a negative test confirms it rejects an unsafe update.

**Execution constraint:** the current connector could read rulesets but received HTTP 403 for branch-protection reads and exposes no ruleset write action. This task requires the repository owner's administrative GitHub settings interface or an explicitly authorized administration connection.

### Task 3: Make the account and ecosystem entry coherent

**Surfaces:** account profile, repository descriptions/topics, public portfolio entry, README navigation and documentation indices.

- [ ] Inspect whether the special GitHub profile repository exists and identify the profile fields actually editable by the available connection.
- [ ] Define a single ecosystem map with product purpose, maturity, domain boundary and entry links for the six repositories.
- [ ] Keep repository descriptions factual and distinct; use consistent topic vocabulary without duplicating every topic everywhere.
- [ ] Review pinned repository order as a product-discovery path, not a popularity ranking.
- [ ] Keep all local README languages aligned and link back to the canonical shared standards.

**Acceptance:** a new visitor can understand the portfolio and choose the right project without reading every repository.

**Execution constraint:** the current connector can read the authenticated profile but does not expose profile-editing or pin-management actions. Do not claim these settings changed unless a permitted GitHub operation confirms it.

### Task 4: Standardize GitHub issue intent

**Repositories:** one repository-specific PR per repository, including Kaskad only for generic issue lifecycle and scientific-governance fields.

- [ ] Inspect existing issue templates/forms, labels and contribution guidance.
- [ ] Design a concise intent-first intake: problem, expected result, affected object, observed evidence, environment and safety/risk.
- [ ] Keep forms domain-specific: hardware evidence for Pytyliki/OPlague, language/compiler diagnostics for Reaper, audio/rendering for VentuSample, boot/runtime/system evidence for DAK, mathematical claim/evidence status for Kaskad.
- [ ] Remove only confirmed duplicate routes; keep security reporting separate.
- [ ] Validate YAML and ensure forms work with partial answers where safe.

**Acceptance:** issue forms route work to the correct owner and collect enough evidence without demanding irrelevant fields.

### Task 5: Standardize Pull Request evidence

**Repositories:** separate PR per repository.

- [ ] Inspect existing PR templates, CI gates and review practices.
- [ ] Add a compact PR structure: intent, scope, contract/API impact, tests, evidence, risk, rollback and acceptance criteria.
- [ ] Require a statement distinguishing implemented behavior from documentation, prototype and planned work.
- [ ] Add domain-specific evidence fields without duplicating CI output.
- [ ] Keep the independent approval gate separate from author and bot automation.

**Acceptance:** every PR explains what changed, why it is safe and how the result was verified.

### Task 6: Apply the 10–15 semantic-center model to DAK

**Repository:** DAK.

- [ ] Inspect the live desktop, navigation, app catalog, setup flows, read-only diagnostics and recovery paths.
- [ ] Build a traceable map from current UI elements to user intents, objects and expected outcomes.
- [ ] Choose only applicable semantic centers; consolidate duplicate entry points without hiding system-level controls.
- [ ] Define macro-action contracts including permissions, side effects, resource budgets, idempotency and recovery.
- [ ] Add tests for navigation, focus, keyboard paths, context changes and destructive-action confirmation.
- [ ] Implement one vertical slice and submit it as a focused PR before migrating another center.

**Acceptance:** one end-to-end task becomes simpler while existing system boundaries and accurate status reporting remain intact.

### Task 7: Apply product-specific semantic maps

Create an independent plan and PR series for each repository after its source/UI/CLI audit.

- **Reaper:** language authoring, module composition, editor/workbench, diagnostics, compilation, IR/ABI verification and package/runtime operations.
- **Pytyliki:** processor inventory, bounded measurements, comparison, memory and native-ABI inspection, diagnostics and evidence export.
- **OPlague:** read-only device view, bounded package inspection, candidate comparison, evidence graph, reports and safe recovery.
- **VentuSample:** sample creation, sound shaping, arrangement, offline render, DSP validation and pack export.
- **Kaskad:** no UX-center consolidation; retain its scientific navigation and mathematical epistemic model. Apply only generic GitHub issue/PR and branch-safety conventions.

For each repository:
- [ ] Inspect all affected entry points, source owners, tests and contracts.
- [ ] Record current behavior and baseline before changing it.
- [ ] Select the smallest independently useful vertical slice.
- [ ] Write behavior tests before implementation and observe the expected failure.
- [ ] Implement in the repository's native stack; preserve the product-specific boundaries.
- [ ] Run targeted and full relevant verification.
- [ ] Review the diff, submit a focused PR and do not auto-merge without the independent gate.

### Task 8: Consolidate automation without erasing domain behavior

**Surfaces:** reusable GitHub Actions, local workflows, scripts and cross-repository contract checks.

- [ ] Inventory workflow purpose, triggers, permissions, cache, artifacts and consumers.
- [ ] Identify truly identical routines before extracting reusable workflows.
- [ ] Keep project builds, hardware/OS checks, audio checks, scientific checks and release gates domain-owned.
- [ ] Use least-privilege permissions, pinned actions, cancellation rules, explicit timeouts and bounded artifacts.
- [ ] Add idempotency and safe retry behavior to mutating automation.
- [ ] Remove a duplicate only after the replacement produces equivalent or stronger evidence.

**Acceptance:** fewer duplicated mechanisms without fewer meaningful checks or weaker safety.

### Task 9: Unify release and evidence presentation

**Repositories:** separate PR per repository.

- [ ] Inventory release formats, artifacts, manifests, signatures/checksums and support matrices.
- [ ] Standardize the evidence envelope where existing schemas permit, without replacing product-native artifact formats.
- [ ] Publish maturity and platform compatibility from current evidence, not from aspirational roadmaps.
- [ ] Ensure release notes link to source commit, checks, artifacts and known limitations.

**Acceptance:** each release is reproducible within its stated scope and clearly distinguishes supported, experimental and planned behavior.

### Task 10: Measure and continuously review the experience

- [ ] Define baseline task scenarios per product.
- [ ] Measure action-discovery time, completion time, navigation duplication, error rate and accessibility outcomes where real measurements are available.
- [ ] Review cognitive load and visual density with task evidence rather than subjective scores alone.
- [ ] Check repository contracts and links on a schedule without opening noisy PRs for unchanged output.
- [ ] Produce one actionable improvement at a time and preserve an audit trail.

**Acceptance:** ongoing improvements are traceable to observed friction and do not inflate unsupported quality claims.

---

## Delivery order

1. DAK shared architecture document and index entry.
2. Administrative main-branch protection in all six repositories.
3. Ecosystem/account entry points.
4. Intent-first GitHub Issues and PR evidence.
5. DAK semantic-centre vertical slice.
6. Reaper and Pytyliki integration slices.
7. OPlague and VentuSample integration slices.
8. Automation deduplication, release evidence and measurement.
9. Kaskad generic governance only; no UX monolithization.

## Completion rule

The program is not complete because this plan exists or because every repository has a checklist. A workstream is complete only when its PR is merged after independent review, the required CI is green for the exact merged commit, and the corresponding acceptance evidence is linked from the owning repository.
