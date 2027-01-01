# OPlague — NextGen roadmap

**Repository:** Ivan-VHS/OPlague  
**Domain:** Read-only Windows device inventory and bounded driver-package evidence analysis  
**Release train:** nextgen-2026.12

## Step 1 — Foundation and contract hardening

Unify device snapshots and package inspection into a signed-evidence record: normalized IDs, source and collection time, package hashes, parser limits, signature state and match rationale. Add malformed INF, path traversal, oversized archive and ambiguous hardware-match fixtures.

Deliverables: immutable project identity; provided/consumed contract IDs; canonical exchange envelope; domain receipt; stdlib validator; negative tests; isolated CI gate.

## Step 2 — Domain adapters and integration readiness

Introduce preview-only Driver Plan contract with preconditions, recovery requirements, exact target identity and manual approval state. Keep apply stage disabled; reserve a separate Privilege Broker boundary without shipping a privileged executor.

Exit gate: consumer-side schema validation, source provenance, least-privilege boundaries and reproducible fixtures must exist before runtime adapters are enabled. This overlay prepares contracts; it does not claim a runtime adapter is shipped.

## Non-negotiable boundaries

Inspection remains read-only; never install, load, disable or remove a driver. Package parsing is bounded. Signatures and hardware matches are evidence, not permission. Any future remediation requires a separate reviewed, user-authorized privileged broker.

## Definition of done

- Stable project and capability identifiers.
- Emitted artifacts use declared provided contracts.
- Consumed contracts are version-pinned and validated.
- Negative tests reject foreign producers, undeclared contracts and payload tampering.
- CI validates this additive layer and does not replace native project CI.
- Existing behavior remains unchanged until a separately reviewed implementation PR adds runtime adapters.
