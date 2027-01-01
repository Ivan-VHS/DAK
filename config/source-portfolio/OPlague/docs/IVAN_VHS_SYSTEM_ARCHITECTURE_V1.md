# OPlague — Ivan-VHS repository architecture profile

**Portfolio:** Ivan-VHS  
**Product:** OPlague  
**Primary domain:** device inventory, driver/package evidence and controlled lifecycle planning  
**Architecture mode:** domain_workbench  
**Local centre:** Steward / Device Graph

This profile adapts the [Ivan-VHS System Architecture v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_SYSTEM_ARCHITECTURE_V1.md) to this repository. It is an ownership and path map, not a completion claim. The machine-readable record is [.vhs/repository-architecture.v1.json](../.vhs/repository-architecture.v1.json). Naming follows the [Ivan-VHS Naming Standard v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_NAMING_STANDARD_V1.md).

## Local centre

Normalize devices and packages, evaluate compatibility evidence, stage reviewable plans and record authorized changes and recovery.

This repository remains authoritative for its domain. Peer contributions are reviewed and adapted; they do not create hidden runtime dependencies or transfer domain ownership.

## Layer map

| Layer | Fit / state | Existing path anchors | Responsibility |
|---|---|---|---|
| foundation | native / mapped | crates/, src/ | Bounded parsing, identity normalization and package inspection primitives. |
| contracts | native / mapped | schemas/, data/ | Versioned device, package, driver-plan and change-receipt records. |
| systems | native / mapped | oplag/, oplague/ | Device graph, package lens, matching and lifecycle planning. |
| frameworks | adapted / mapped | crates/, automation/ | Typed inspection workflows and safe operation lifecycle. |
| subroutines | native / mapped | automation/, integrations/ | Package normalization, metadata comparison and report assembly. |
| applications | adapted / mapped | apps/, ui/ | Inspection and controlled lifecycle workbench. |
| tools | native / mapped | tools/, scripts/ | Focused inspection, reporting and conformance tools. |
| design | adapted / mapped | design-system/, assets/ | Evidence presentation, status and recovery UX. |
| coordination | adapted / mapped | automation/, integrations/ | Local workflow coordination and versioned peer artifacts. |
| flagship | adapted / mapped | apps/, ui/ | Workbench composition over inspection and lifecycle services. |
| delivery | native / mapped | Cargo.toml, build.rs, tests/ | Build, tests and package-inspection conformance. |

**Mapping semantics:** “mapped” means the listed path anchor exists in the repository tree. It does not certify implementation completeness, coverage or runtime behavior. “planned” and “not applicable” are deliberate decisions. No placeholder folders are created merely to imitate another repository.

## Peer contribution routes

- **Reaper — incoming, candidate:** Cross-project policy and workflow contracts
- **Pytyliki — incoming, candidate:** Bounded native parsing and host evidence primitives
- **Pytyliki — outgoing, candidate:** Device/package evidence summaries and read-only receipts
- **DAK — outgoing, candidate:** Device/package evidence snapshots for OS integration planning
- **Ynifed — outgoing, candidate:** Decision, authorization and change provenance references
- **SAM — incoming, candidate:** Release and merge-evidence workflow patterns
- **MEMENTO — outgoing, candidate:** Optional review/recovery follow-up references
- **VentuSample — incoming, not_applicable:** No audio/DSP domain overlap; no audio engine or driver-control behavior is transferred.
- **Kaskad — incoming, candidate:** Evidence-kind and claim-status discipline may improve provenance and confidence reporting for device matches.
- **Kungen — incoming, not_applicable:** No curriculum/device lifecycle domain overlap.
## Local guardrails

- Inspection and planning are unprivileged by default.
- Parsing or matching never executes a driver/package payload.
- Applying a plan requires explicit authorization, recovery strategy and audit receipt.
- A hardware-ID match is a candidate, not a compatibility certificate.

## Next implementation gate

1. Audit mapped paths against source, tests, workflows and current feature evidence.
2. Select one end-to-end domain vertical slice and make its canonical service/record the source of truth.
3. Validate contracts and dependency direction in CI.
4. Connect applications and tools to canonical services without duplicating domain behavior.
5. Accept peer contributions individually with provenance and conformance evidence.

“100%” is reserved for acceptance criteria verified against implementation, tests, build, packaging and supported-environment evidence.
