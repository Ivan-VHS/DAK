# NEXT-10 — Backend domain and contract consolidation

**Repository:** Ivan-VHS/DAK (canonical ecosystem engineering host)
**Branch:** feat/backend-domain-contract-consolidation-2026-12-04
**Status:** In progress — shared standard and ADR committed on the working branch; specialist entry-point consolidation is tracked in their own repositories.

## Known / Inferred / Unknown

### Known
- DAKOS already federates Reaper, Pytyliki, OPlague and VentuSample as exact pinned Git submodules.
- The federation registry validates repository identity, license, paths, optional/required dependency references and cycles.
- The integration graph records versioned producer/consumer interfaces and evidence-backed maturity states.
- Reaper owns language and policy semantics; Pytyliki owns low-level native mechanisms; VentuSample is offline-first; OPlague's device/package inspection is read-only.
- DAKOS already has a shared backend standard, backend profile validator, a SaaS Common v1 persistent adapter and focused pgTAP tests.
- Reaper has separate reference-runtime, local backend-server, storage and typed-IR backend modules; the native C17 typed-IR emitter is intentionally bounded and emits C source.

### Inferred
- The most useful shared backend additions are deterministic domain boundaries, explicit environmental inputs, canonical schema ownership, selective audit/event use and explicit cache invalidation.
- Reaper and VentuSample local copies of the generic backend standard can be replaced by small project-specific entry points that point to DAK's canonical version.

### Unknown
- Remote CI results for the new documentation/ADR commits are not yet available.
- No complete repository-wide runtime build was run as part of this documentation-first increment.

## Ten-stage rolling forecast

| # | Outcome | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect existing architecture, standards, source owners and validation paths | Source tree, profiles, federation graph and backend modules inspected | Reconcile stale documentation against current source | High | Verified — 2026-12-04 |
| 2 | Choose federation-first architecture and define non-goals | Preserve independent repos, build systems, runtime boundaries and exact pins | Avoid a forced monorepo or universal hosted backend | High | Verified — 2026-12-04 |
| 3 | Extend canonical backend standard with deterministic domain, typed value and schema lifecycle rules | Standard v1.1 contains testable requirements and non-goals | Avoid imposing pure-function rules on stateful adapters | High | In progress — committed on branch |
| 4 | Record durable architecture decision and link it from ADR index | ADR-0003 indexed and linked to current validators | Do not supersede existing ownership ADRs silently | High | In progress — committed on branch |
| 5 | Replace Reaper's duplicate generic backend standard with a project-specific pointer | Local page links to canonical standard and states the real runtime/backend limits | Preserve Reaper-only compiler and backend details | High | Ready — separate Reaper branch |
| 6 | Replace VentuSample's duplicate generic backend standard with an audio-specific pointer | Local page records offline DSP, Qt boundary, Reaper adapter and deterministic numeric constraints | Do not imply live audio or plugin-host parity | High | Ready — separate VentuSample branch |
| 7 | Confirm Pytyliki and OPlague use the canonical standard without duplicating it | Existing pointers and local backend profiles remain valid | Correct only if source evidence shows drift | High | Predicted |
| 8 | Confirm Kaskad remains a mathematical research corpus, not a service backend | No theorem/proof/notation changes; retain its own domain standard | Do not turn research support into a new hosted service | High | Predicted |
| 9 | Run relevant federation, Reaper backend and specialist build checks through their CI gates | Commands and CI results recorded per repository and target | Remote tests may be unavailable or require platform-specific runners | Medium | Predicted |
| 10 | Review PR diffs, merge only after required checks, then refresh the next horizon | No unreviewed direct-main edits; all claims match CI evidence | Protected branches and required reviews remain authoritative | High | Predicted |

## Current branch evidence

- Canonical backend standard: `docs/BACKEND_ENGINEERING_STANDARD.md` (v1.1).
- Architecture decision: `docs/adr/0003-deterministic-domain-core-and-schema-ownership.md`.
- ADR index: `docs/adr/README.md`.
- No production runtime behavior or database schema is changed by this DAK documentation increment.
