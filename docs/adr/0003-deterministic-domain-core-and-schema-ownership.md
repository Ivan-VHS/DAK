# ADR-0003: Deterministic domain core and canonical contract ownership

- **Status:** Proposed — pending PR review and merge
- **Date:** 2026-12-04
- **Scope:** Ivan-VHS repository federation and backend architecture

## Context

The ecosystem contains different execution and release models: Reaper owns language semantics and policy, Pytyliki owns low-level native mechanisms, DAKOS provides the integration/OS boundary, and specialist applications retain their own domain engines. A forced physical monorepo, universal service layer or shared copy of every type would erase useful ownership boundaries. At the same time, duplicated schemas, ambient nondeterminism and inconsistent state contracts make cross-project behavior difficult to verify.

## Decision

1. **Keep the federation as the canonical source structure.** Specialist repositories retain independent histories, build systems and release cadence. DAKOS coordinates exact source pins and versioned integration edges; it does not absorb peer domain logic. Cross-project dependency graphs remain acyclic and validated.
2. **Assign one semantic owner to each domain concept.** Reuse shared types only when their identity, invariants and lifecycle are genuinely identical. Keep domain entities, value objects, transport DTOs, persistence records and compiler IR representations distinct, with explicit mapping at boundaries.
3. **Keep domain decisions transport-independent.** Express deterministic rules as pure transformations where appropriate. Supply time, randomness, caller identity, environment snapshots and other nondeterministic inputs through explicit ports or request context. Side effects remain in capability-gated adapters.
4. **Use strong value types where they enforce invariants.** Identifiers, currencies, units, ranges and versions should not be interchangeable when the domain says they are not. Do not create empty wrapper abstractions or a universal type package without a real shared semantic owner.
5. **Give every persistent or cross-project schema one canonical owner.** Generate or pin consumer validators from that source. Breaking changes receive a new major contract version and a migration or explicit rejection path; additive changes are accepted as compatible only after producer/consumer fixtures pass.
6. **Use event sourcing selectively.** Append-only audit records are appropriate for accountable state transitions. A fully event-sourced aggregate is required only when history, replay or reconstruction is a product requirement. Audit records are not automatically replay commands.
7. **Treat caches as derived state.** Add them only after measurement, use deterministic versioned keys and explicit invalidation/capacity rules, and keep the authoritative owner independent of the cache.
8. **Enforce architecture in CI.** Validate dependency graphs, exact repository pins, contract versions, schema mirrors and focused compatibility fixtures. A documented contract or catalog entry alone does not establish runtime capability.

## Consequences

- Backend modernization proceeds as small vertical slices within the owning repository instead of a broad repository merge.
- Reaper remains the owner of language semantics and policy contracts; Pytyliki remains the low-level native mechanism provider; DAKOS remains the federation and OS integration host.
- The existing Reaper/Pytyliki/DAK/VentuSample/OPlague boundaries and their current maturity labels remain authoritative. No new kernel, hosted service, RT audio engine or native language parity is implied by this ADR.
- Bazel, Nix, microservices, event sourcing and distributed caching are not mandatory technologies. Use the simplest existing toolchain that satisfies the contract.
- Project-specific requirements may narrow this standard; they may not silently broaden a project's trust or runtime boundary.

## Verification

Use the existing checks for the affected repository and contract:

- DAKOS repository federation: `python tools/federate_repositories.py validate` and `python -m unittest tests.test_repository_federation -v`.
- DAKOS integration graph: `node tools/validate_ecosystem.mjs` and its repository-federation CI job.
- Reaper backend semantics: `python -m unittest tests.test_conformance tests.test_backend -v` plus the focused typed-IR/backend workflow when native files change.
- Specialist native projects: the exact CMake/CTest or project-specific commands documented in their architecture entry points.

Only completed checks on the reviewed revision may be reported as verified.
