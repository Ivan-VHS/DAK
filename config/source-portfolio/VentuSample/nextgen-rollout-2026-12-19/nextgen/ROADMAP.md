# VentuSample — NextGen roadmap

**Repository:** Ivan-VHS/VentuSample  
**Domain:** Dedicated offline audio production, deterministic sample generation and DSP workstation  
**Release train:** nextgen-2026.12

## Step 1 — Foundation and contract hardening

Formalize CrateGraph sessions: source fingerprints, chop markers, musical grid, deterministic seed, route graph, DSP parameters and render settings are versioned. Add reproducibility tests for output hashes and explain intentional nondeterminism.

Deliverables: immutable project identity; provided/consumed contract IDs; canonical exchange envelope; domain receipt; stdlib validator; negative tests; isolated CI gate.

## Step 2 — Domain adapters and integration readiness

Add render receipts and pack manifests with PCM format, sample rate, channel layout, peak/RMS/loudness, source lineage and hashes. Connect to Mora only via launcher manifest; audio engines remain only here.

Exit gate: consumer-side schema validation, source provenance, least-privilege boundaries and reproducible fixtures must exist before runtime adapters are enabled. This overlay prepares contracts; it does not claim a runtime adapter is shipped.

## Non-negotiable boundaries

Audio and DSP stay in VentuSample. Fixed seeds, source fingerprints, versions and render settings define reproducibility. I/O and project sizes remain bounded; route cycles and latency must be checked before print.

## Definition of done

- Stable project and capability identifiers.
- Emitted artifacts use declared provided contracts.
- Consumed contracts are version-pinned and validated.
- Negative tests reject foreign producers, undeclared contracts and payload tampering.
- CI validates this additive layer and does not replace native project CI.
- Existing behavior remains unchanged until a separately reviewed implementation PR adds runtime adapters.
