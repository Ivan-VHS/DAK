# DAK — NextGen roadmap

**Repository:** Ivan-VHS/DAK  
**Domain:** Duck OS kernel foundation, native ABI, Mora shell, application catalogue and services  
**Release train:** nextgen-2026.12

## Step 1 — Foundation and contract hardening

Make the Mora application catalogue contract executable: strict validation of app identity, entrypoint, runtime, platform, required capabilities, signature/hash state, lifecycle and failure behavior. Emit a launch decision report that explains allow/deny without launching unknown code.

Deliverables: immutable project identity; provided/consumed contract IDs; canonical exchange envelope; domain receipt; standard-library validator; negative tests; isolated CI gate.

## Step 2 — Domain adapters and integration readiness

Define DABI64-facing contracts for package metadata, process/session events, capability grants and application lifecycle. Add Mora projection adapters and test workbenches through manifests. Keep host shell, emulator and kernel session distinct; do not bundle applications into the kernel.

Exit gate: consumer-side schema validation, source provenance, least-privilege boundaries and reproducible fixtures must exist before runtime adapters are enabled. This overlay prepares contracts; it does not claim the runtime adapter is shipped.

## Non-negotiable boundaries

The operating system is named Duck; DAK is the repository name. Mora is a desktop shell, not the kernel. Host previews do not prove kernel sessions. Only validated app manifests and explicit capability policy may authorize launch. Potreby remains under projects/potreby/.

## Definition of done

- Stable project and capability identifiers.
- Emitted artifacts use declared provided contracts.
- Consumed contracts are version-pinned and validated.
- Negative tests reject foreign producers, undeclared contracts and payload tampering.
- CI validates this additive layer and does not replace native project CI.
- Existing behavior remains unchanged until a separately reviewed implementation PR adds runtime adapters.
