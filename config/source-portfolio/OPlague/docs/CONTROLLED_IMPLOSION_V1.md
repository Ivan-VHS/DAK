# Controlled Implosion Standard v1

**Status:** evidence-architecture and review policy; inspection behavior remains unchanged.

## 1. Meaning and scope

Implosion is a physical inward collapse; the word also has a specialized phonetic use and a figurative organizational meaning. OPlague uses the phrase **controlled evidence implosion** as a project-specific analogy: many bounded, source-specific observations converge into one reviewable evidence case without collapsing their provenance or authority.

This does not make OPlague a malware verdict engine, driver installer or remediation system.

## 2. Canonical evidence shape

`device / package / saved report → bounded read-only adapters → normalized facts + provenance → candidate relations → evidence case`

The target is a shared evidence envelope, not one giant parser. Device inventory, INF/ZIP/UDRV inspection, signature metadata, hardware-ID candidate matching, OPL plans and the desktop remain separate adapters with separate trust and platform boundaries.

## 3. Invariants

1. Inspection is read-only: never install, remove, enable, disable, load or modify drivers; never flash firmware or execute package payloads.
2. Imported files are untrusted. Validate paths, counts, sizes, recursion and time budgets before processing.
3. Every normalized fact retains source identity, extraction method, timestamp or fixture provenance where applicable, and parser warnings.
4. A hash proves byte identity only; it is not a publisher signature.
5. A signed package is not thereby proven safe.
6. An exact hardware-ID candidate is not a compatibility certification.
7. Unknown fields and unsupported formats remain explicit; they are not silently discarded or interpreted as safe.

## 4. Application procedure

1. Inventory all evidence producers and consumers.
2. Define the smallest shared envelope for provenance, bounded facts, warnings and review status.
3. Keep format-specific parsers and operating-system inventory collectors isolated.
4. Normalize only fields whose semantics are genuinely equivalent; retain original values and source references.
5. Keep candidate generation separate from human compatibility or safety decisions.
6. Add malformed, oversized, conflicting, unknown-field and interrupted-input fixtures.
7. Retire duplicate report shapes only after downstream readers and archived records have a tested migration path.

## 5. Acceptance evidence

Tests must prove read-only behavior, parser resource limits, provenance retention, stable normalized identifiers, signature-field interpretation and non-equivalence of hashes to authenticity. Rust workspace tests and Python workbench tests must remain scoped to the surfaces they actually exercise. The UI must display unknown, incomplete and candidate states without promoting them to verified facts.

Measure duplicated evidence fields and conversion paths, but do not merge adapters merely to reduce module count. A compact report that hides where a fact came from is a failed implosion.

## 6. Stop conditions

Stop when a transformation removes source attribution, weakens resource limits, turns a candidate into a verdict, widens file access, or introduces a write/execute path into a read-only workflow.

## 7. Terminology note

This document defines an OPlague-specific evidence-convergence method. It is not a recognized physical process or a new malware classification.

## Sources

- [Académie française: implosion](https://www.dictionnaire-academie.fr/article/A9I0413).
- [FEMA P-2055-2: structural collapse-mode terminology](https://www.fema.gov/sites/default/files/documents/fema_rm-femap-2055-2-cordoningearthquakedamagedbuildings.pdf) — context for the structural use of “implosion”.
- [Bozeman, organizational implosion](https://doi.org/10.1177/0275074010381781).
