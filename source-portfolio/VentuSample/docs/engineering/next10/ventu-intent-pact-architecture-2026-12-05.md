# NEXT-10: Ventu intent–pact architecture

**Date:** 2026-12-05  
**Repository:** `Ivan-VHS/VentuSample`  
**Baseline:** `a9f49e3596fe2fc6d8011259d155efbe0884526d` (`main`)  
**Outcome:** Translate *VENTU: The Architecture of the Unseen* into a user-authorized, offline intent-to-pact direction that complements ADR-0003 without claiming ambient sensing, autonomous execution or persistent cognitive memory.

## Known / Inferred / Unknown

### Known

- VentuSample remains an offline audio/sample-generation and DSP workstation with a C++20 domain core, bounded native DSP, CMake/CTest and optional Qt 6 presentation.
- `CreativeSession` has bounded source identifiers/digest fields and a bounded ordered event collection; it validates and serializes a deterministic canonical JSON representation.
- `RuntimeTransaction` supports bounded in-memory staged bytes, CRC32 validation, generation checks, snapshots, commit and rollback. The source explicitly describes it as in-memory only.
- The current product contract and language profile prohibit implicit external execution and retain the Reaper/Pytyliki/C++20 ownership boundaries.
- Existing Qt workflows, session/preset contracts, offline diagnostics, import/export and rendering remain the implementation source of truth.

### Inferred

- The manifesto's five cognitive layers can be mapped onto explicit in-app inputs, typed interpretation, plan validation, allow-listed offline operations and reviewable session evidence.
- A Pact should be a typed, versioned, deterministic plan object rather than executable text.
- The three laws can be enforced through precondition checks, bounded staging, evidence receipts and risk-based user confirmation.
- An optional local semantic model may help interpret natural-language requests later, but it must not become a prerequisite or an authority to execute operations.

### Unknown

- Whether all existing workflows can be represented by a common Pact without flattening important domain-specific semantics; begin with a small, separately tested set.
- The correct persistence and retention contract for long-lived operation history; current session serialization does not establish durable append-only storage.
- Whether a future local model can meet latency, quality, privacy and resource requirements on supported target hardware.
- Which filesystem-specific guarantees are available for multi-artifact commit/recovery on every supported platform.

## Cognitive stack mapping

| Stage | Project mapping | Current status |
|---|---|---|
| Sensory Cortex | Explicit in-app UI events, user-selected audio assets, typed parameters and requested offline measurements | Existing bounded inputs; ambient sensors excluded |
| Semantic Weaver | Existing parsers/forms and future optional local semantic adapter | No general interpreter or LLM is claimed |
| Covenant Engine | Versioned typed Pact, deterministic validation, risk and approval policy | Proposed |
| Iron Hand | Allow-listed offline generator, DSP and import/export APIs | Existing bounded operations; no autonomous executor or general restore API is claimed |
| Memory Vault | Creative-session data, source provenance, operation receipts and future versioned persistence | Partial foundations; no durable global journal |
| Dialogue / Ambient Interface | Proposed contextual plan preview, clarification, status and history in the visible Qt desktop | Existing GUI remains primary; plan preview/history are future extensions; no background agent |

## Rolling ten-stage forecast

| # | Stage / outcome | Dependency | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Inspect the manifesto, repository contracts, architecture and existing session/transaction code | None | Source lines and implementation boundaries inspected; Known/Inferred/Unknown recorded | Do not generalize from file names or aspirational docs | High | Verified |
| 2 | Map the five-layer cognitive stack and three laws to the offline workstation | Stage 1 | Each concept has a product mapping, maturity label and explicit non-goal | Prevent ambient sensing and autonomous-OS scope creep | High | Verified |
| 3 | Record the user-authorized intent–pact decision | Stage 2 | ADR-0004 drafted with typed Pact contract, policy, security boundary and gates | Must complement ADR-0001/0002/0003 | High | Proposed in this PR |
| 4 | Reconcile architecture, contributor rules and documentation indexes | Stage 3 | Architecture guide, AGENTS, ADR index and docs index point to one canonical decision | Avoid duplicate or contradictory requirements | High | Proposed in this PR |
| 5 | Define a versioned Pact schema and typed operation catalogue | Stage 4 | Schema rejects unknown operations and invalid/oversized inputs; operation semantics reviewed | Keep vocabulary small; do not create an arbitrary command framework | Medium | Forecast |
| 6 | Implement a deterministic preview-only Pact validator for one or two offline workflows | Stage 5 | Golden canonical plans, stale-precondition tests and negative tests pass without executing file changes | Use existing product APIs; do not add a model dependency | Medium | Forecast |
| 7 | Add a Qt plan preview and risk-specific confirmation flow | Stage 6 | UI shows intent, target, planned changes, evidence, output path and exact confirmation scope | Preserve existing GUI and accessibility; no background execution | Medium | Forecast |
| 8 | Connect allow-listed execution to bounded offline APIs with staged output | Stage 7 | Failure injection, no-overwrite, partial-failure and recovery tests pass; audio parity preserved | Do not claim multi-file atomicity without platform evidence | Medium | Forecast |
| 9 | Define durable session receipts, restore, retention and export semantics | Stage 8 | Versioned storage schema and migration/restore/retention tests exist; user can inspect and control history | Current in-memory transaction is not a persistent event log | Medium | Forecast |
| 10 | Evaluate an optional local semantic adapter under privacy and adversarial gates | Stages 5–9 | Offline-only/no-fallback behavior, resource limits, prompt-injection tests and deterministic fallback are demonstrated | Omit the model entirely if quality or resource evidence is inadequate | Low | Forecast |

## Execution log

- **2026-12-05 — Source review:** read the complete 191-line manifesto; inspected `AGENTS.md`, `project-contract.json`, `.vhs/language-profile.v1.json`, `docs/ARCHITECTURE.md`, ADR-0001/0002/0003, `CreativeSession`, `RuntimeTransaction` and the corresponding tests.
- **Boundary decision:** preserve the offline audio product, visible Qt interface, deterministic render contract and existing language ownership. Treat the Autonomous Cognitive Entity language as a future interaction direction, not an implemented capability.
- **Evidence note:** `CreativeSession` events are bounded session data and canonical serialization; `RuntimeTransaction` is bounded in-memory state with CRC32 and rollback. Neither proves durable event sourcing, cryptographic authenticity or persistent memory.
- **2026-12-05 — Stages 2–4:** record the five-layer mapping, three laws, Pact contract, explicit sensing policy, optional-local-model rules, non-goals and implementation gates in ADR-0004; reconcile the architecture and contributor references.
- **Verification limit:** this change is documentation and decision architecture only. It does not implement a Pact schema, LLM, agent, sandbox, persistent journal, sensor service or new executor. Runtime behavior is unchanged; no build/test pass is claimed from documentation edits.
