# OPlague — Ecosystem Boundary Contract

**Status:** architectural boundary policy, 2026-12-16. This document defines ownership and integration rules; it does not declare every planned capability implemented.

## Product responsibility

OPlague owns device inventory, driver-package inspection, hardware-identity matching, compatibility evidence, bounded lifecycle planning, and auditable results for explicitly authorized device operations.

## Current capability versus target architecture

- **Implemented inspection path:** read-only device and package inspection, metadata extraction, candidate matching, and local evidence records.
- **Target lifecycle path:** staged driver/device changes through a narrow privileged broker, explicit authorization, recovery planning, verification, and change receipts.
- A target capability must remain labelled **planned** or **experimental** until its implementation, platform tests, authorization path, failure handling, and recovery evidence pass their release gates.

## OPlague owns

- Device identity and topology records for supported host platforms.
- Bounded parsing and provenance for driver packages and related metadata.
- Match explanations based on exact identifiers and explicitly stated compatibility evidence.
- Versioned driver plans, authorization boundaries, recovery points, and change receipts when the lifecycle path is implemented.

## OPlague does not own

- General CPU characterization or benchmark scoring — Pytyliki owns that domain.
- The operating-system kernel, native driver ABI, or host security policy — DAK owns those OS-level contracts.
- General-purpose language semantics — Reaper owns those.
- Malware verdicts, universal driver-safety certification, or guarantees of atomic hardware rollback.
- Audio production or DSP — VentuSample owns that domain.

## Approved integration boundaries

| Peer | Permitted exchange | Must not be inferred |
|---|---|---|
| Pytyliki | Versioned host-capability or measurement evidence with provenance | A benchmark is not a driver-compatibility verdict |
| DAK | Versioned device/driver ABI and platform capability contracts | A host-side OPlague action is not a kernel feature |
| Reaper | OPL syntax/tooling support through an explicit adapter | OPL is not a replacement general-purpose language |
| SAM | Repository change evidence through GitHub PR/check interfaces | OPlague does not decide merge eligibility |

These are contract directions, not claims that every adapter is already implemented.

## Mandatory rules for cross-repository changes

1. Use a versioned schema/API/ABI and name its owning repository.
2. Exchange evidence and stable identifiers; do not copy another product's private database or internal module.
3. Separate observed facts, compatibility hypotheses, policy decisions, user authorization, and operation results.
4. Fail closed on unknown versions, ambiguous device identity, stale evidence, insufficient privilege, or failed integrity checks.
5. Any host-changing operation requires a preview, explicit authorization, bounded scope, cancellation/timeout behavior, an available recovery strategy, and a recorded result.
6. A signature, hash, or exact hardware-ID match is evidence, not a blanket safety guarantee.

## Change acceptance

A cross-project change is ready only when ownership is clear, the contract is versioned, malformed and unsupported inputs are tested, the current read-only path remains intact, platform-specific behavior is verified, security implications are reviewed, and user-facing capability claims match the tested implementation.
