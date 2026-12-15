# Infernal Foundations v1 — DAK Implementation Plan

## Tasks

1. Freeze public C11 APIs and negative/boundary tests for all four slices.
2. Implement LWW-register and PN-counter merges with duplicate, conflict and overflow rejection.
3. Implement SHA-256 and domain-separated CAS IDs; inject trusted-key and signature-verifier providers.
4. Implement bounded Splinter debt recording, scoped gates and evidence-only resolution.
5. Implement fixed-point Power Governor decisions with unknown telemetry semantics.
6. Add Reaper policy mirrors and CMake/CTest wiring without adding host libraries to freestanding kernel targets.
7. Run native CTest and full CI, review bounds and document all provider and hardware limitations.

## Acceptance

The dak-infernal-foundations CTest checks positive, negative, replay, overflow, missing-provider and incomplete-telemetry cases. Existing event journal, RMSP and kernel contracts remain unchanged. No source files are copied from Reaper; DAK uses its own implementation because the repository's current rights notice does not grant a reuse license.
