# Pytyliki — NextGen roadmap

**Repository:** Ivan-VHS/Pytyliki  
**Domain:** C11 hardware characterization, bounded workloads and reproducible performance evidence  
**Release train:** nextgen-2026.12

## Step 1 — Foundation and contract hardening

Harden the measurement evidence path: typed host snapshot, capability provenance, versioned runbook, explicit stop conditions, statistically described repetitions and deterministic receipt hashing. Add negative fixtures for missing units, unbounded workloads, invalid affinity and incompatible comparisons.

Deliverables: immutable project identity; provided/consumed contract IDs; canonical exchange envelope; domain receipt; stdlib validator; negative tests; isolated CI gate.

## Step 2 — Domain adapters and integration readiness

Introduce the PytyRe processor-control exchange: versioned capability requests and bounded scheduling proposals shared with Reaper, plus a native ABI conformance harness. Keep platform callbacks deny-by-default and the Workbench as a projection over the same service layer.

Exit gate: consumer-side schema validation, source provenance, least-privilege boundaries and reproducible fixtures must exist before runtime adapters are enabled. This overlay prepares contracts; it does not claim the runtime adapter is shipped.

## Non-negotiable boundaries

Host discovery remains read-only; workloads are bounded; receipts cannot trigger privileged host tuning; comparisons require compatible provenance.

## Definition of done

- Stable project and capability identifiers.
- Emitted artifacts use declared provided contracts.
- Consumed contracts are version-pinned and validated.
- Negative tests reject foreign producers, undeclared contracts and payload tampering.
- CI validates this additive layer and does not replace native project CI.
- Existing behavior remains unchanged until a separately reviewed implementation PR adds runtime adapters.
