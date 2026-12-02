# Ecosystem automation contract

> Version: 1.0.0  
> Date: 2026-12-02  
> Status: normative proposal for Triple AI Hub, GitHub integration and repository governance

## 1. Purpose

Make multi-repository work reproducible and reviewable. Qwen, Gemini and Copilot are proposal-producing agents, not authorities over repository state. The orchestrator coordinates work; deterministic validators decide whether a proposal satisfies machine-checkable contracts; repository policy governs whether it may merge.

## 2. Repository inventory

Every inventory row records:

- canonical repository identity and owner;
- repository class: engineering or package;
- default branch and observed head commit;
- source language and declared architecture contract versions;
- license and third-party notice locations;
- CI workflow identities and latest observed run state;
- active release/artifact channels;
- subsystem status with evidence references;
- observation timestamp and inventory tool version.

The inventory is a snapshot, not a claim of live truth. Each refresh preserves its source commit and observation time.

## 3. Triple AI Hub protocol

Each agent receives the same immutable task envelope:

~~~text
Task = (task_id, repo_id, base_sha, scope, constraints, acceptance_tests, budget)
~~~

Each agent returns a PatchProposal containing:

- exact base SHA and changed paths;
- patch or proposed commits;
- rationale and expected behavior;
- public contract, ABI and schema impact;
- tests claimed, commands actually run and raw results;
- new dependencies and license/provenance declarations;
- unresolved risks and required human decisions.

Treat all agent output as untrusted input. Reject a proposal if it targets a different base SHA, changes files outside scope, invents test evidence, violates a repository language agreement, or omits a required contract migration.

## 4. Deterministic integration

~~~text
collect -> normalize -> diff -> validate -> test -> compare -> review -> publish
~~~

- Normalize proposals against the same base commit.
- Detect overlapping path edits and semantic contract collisions.
- Run schema, formatting, static and repository-specific tests independently of agent claims.
- Compare generated artifacts and manifests against declared deterministic expectations.
- Preserve rejected proposals and validator output as audit evidence.
- Never let one agent approve its own changes or convert its own assertion into a passing check.

The default conflict policy is **stop and request a narrower patch**. Automatic conflict resolution is permitted only for explicitly declared, mechanically mergeable data such as non-overlapping inventory records.

## 5. GitHub connector

The connector is a thin transport adapter. It may read repository metadata, branches, pull requests, workflow runs, checks and rulesets, and may create branches, commits and pull requests when authorized.

It must not:

- infer remote protection from a local JSON file;
- bypass required checks or approvals;
- silently rewrite branch protection;
- commit secrets or credentials into repository files;
- claim a PR is ready because an AI agent reports success.

Every mutating call is tied to a task envelope and exact base SHA. Record GitHub response identifiers in the task ledger.

## 6. Ruleset policy

Use protected main branches with required CI checks, resolved conversations, restricted force-push/deletion and explicit review policy. Zero-review auto-merge is not a default. A remote auto-merge may be enabled only after GitHub confirms the applicable ruleset, all required checks pass, and the change is below the repository's declared risk threshold.

Require human review for changes to:

- security policy, workflows, repository rulesets or permissions;
- kernel boot, memory, driver and privilege boundaries;
- language semantics, compiler IR, VM, ABI and serialized formats;
- mathematical axioms, theorem/proof records or research claim status;
- package signing, release provenance and trusted publisher policy.

Local ruleset templates are desired-state inputs, not evidence that GitHub has applied them. Store remote verification separately.

## 7. Evidence and audit record

For each run preserve task ID, repository, base/head SHA, agent identity, changed paths, validator versions, exact test results, PR URL, review/merge state and artifact hashes.

An inventory or AI report must distinguish OBSERVED, VERIFIED, PROPOSED and UNKNOWN. Do not collapse missing evidence into success.

## 8. Acceptance criteria

The automation slice is implemented only when a deterministic task envelope, proposal validator, patch-scope guard, reproducible test runner and append-only run record exist. The GitHub connector and actual remote rulesets must be tested independently. AI output alone is never a merge condition.
