# Kaskad — NextGen roadmap

**Repository:** Ivan-VHS/Kaskad  
**Domain:** K3 mathematical research, formal definitions, proof obligations and exact finite computation  
**Release train:** nextgen-2026.12

## Step 1 — Foundation and contract hardening

Give every mathematical claim an immutable ID, normalized statement hash, prerequisite links, author/reviewer provenance and explicit epistemic state. Computational runs record finite domain, bounds, algorithm version, checked cases, result digest and limitations.

Deliverables: immutable project identity; provided/consumed contract IDs; canonical exchange envelope; domain receipt; standard-library validator; negative tests; isolated CI gate.

## Step 2 — Domain adapters and integration readiness

Add proof-obligation bundles and publication provenance. Link reviewed derivations, counterexamples and computational sweeps without conflating their evidence classes. Export a mathematical proof-evidence artifact only; no runtime or product integration is introduced.

Exit gate: consumer-side schema validation, source provenance, least-privilege boundaries and reproducible fixtures must exist before runtime adapters are enabled. This overlay prepares contracts; it does not claim the runtime adapter is shipped.

## Non-negotiable boundaries

Kaskad remains mathematics-first and mathematical-only in federation. Finite computation is not a universal proof. Proof, conjecture, refutation and finite computational verification remain separate statuses. No OS, language, IDE, driver or application product scope is added.

## Definition of done

- Stable project and capability identifiers.
- Emitted artifacts use declared provided contracts.
- Consumed contracts are version-pinned and validated.
- Negative tests reject foreign producers, undeclared contracts and payload tampering.
- CI validates this additive layer and does not replace native project CI.
- Existing behavior remains unchanged until a separately reviewed implementation PR adds runtime adapters.
