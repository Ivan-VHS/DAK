# Pytyliki — Ivan-VHS repository architecture profile

**Portfolio:** Ivan-VHS  
**Product:** Pytyliki  
**Primary domain:** native mechanisms, host characterization and performance evidence  
**Architecture mode:** domain_workbench  
**Local centre:** Atlas / Probe / Gauge

This profile adapts the [Ivan-VHS System Architecture v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_SYSTEM_ARCHITECTURE_V1.md) to this repository. It is an ownership and path map, not a completion claim. The machine-readable record is [.vhs/repository-architecture.v1.json](../.vhs/repository-architecture.v1.json). Naming follows the [Ivan-VHS Naming Standard v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_NAMING_STANDARD_V1.md).

## Local centre

Build source-attributed host profiles, run bounded measurement plans and produce reproducible performance receipts.

This repository remains authoritative for its domain. Peer contributions are reviewed and adapted; they do not create hidden runtime dependencies or transfer domain ownership.

## Layer map

| Layer | Fit / state | Existing path anchors | Responsibility |
|---|---|---|---|
| foundation | native / mapped | src/, math/, iron/ | Portable native primitives, checked numeric operations and host characterization. |
| contracts | native / mapped | contracts/, schemas/ | Versioned host profiles, benchmark plans and result receipts. |
| systems | native / mapped | iron/, adapters/, modules/ | Processor, memory, platform and measurement services. |
| frameworks | adapted / mapped | modules/, clife/ | Reusable measurement, lifecycle and capability patterns. |
| subroutines | native / mapped | apsia/, automation/, integrations/ | Bounded workload preparation, normalization and orchestration. |
| applications | adapted / mapped | desktop/, mora/ | Workbench views over the same native/domain services. |
| tools | native / mapped | tools/, scripts/ | Focused diagnostics, benchmarking and developer tooling. |
| design | adapted / mapped | design-system/, assets/ | Visual tokens and assets for Workbench surfaces. |
| coordination | adapted / mapped | clife/, federation/ | Local service registration and declared peer contracts. |
| flagship | adapted / mapped | desktop/, mora/ | Workbench composition over canonical domain services. |
| delivery | native / mapped | CMakeLists.txt, .github/, tests/, conformance/ | Build, tests, conformance and reproducible evidence. |

**Mapping semantics:** “mapped” means the listed path anchor exists in the repository tree. It does not certify implementation completeness, coverage or runtime behavior. “planned” and “not applicable” are deliberate decisions. No placeholder folders are created merely to imitate another repository.

## Peer contribution routes

- **Reaper — incoming, candidate:** Typed policy, compile/workflow contracts and capability declarations
- **Reaper — outgoing, candidate:** hardware-profile.v1 and benchmark-run.v1 evidence
- **DAK — outgoing, candidate:** Host capability evidence and target constraints
- **OPlague — outgoing, candidate:** Read-only processor/platform facts
- **VentuSample — outgoing, candidate:** Optional host profile for offline-render strategy; never audio semantics
- **Kaskad — incoming, candidate:** Exact arithmetic vectors and numeric reference cases
- **SAM — incoming, candidate:** CI evidence and merge-gate patterns
- **Ynifed — outgoing, candidate:** Decision evidence and reproducible hardware receipts
- **MEMENTO — incoming, candidate:** Task/reminder lifecycle patterns for optional benchmark follow-up references; the measurement receipt remains canonical in Pytyliki.
- **Kungen — incoming, not_applicable:** No native runtime or hardware domain overlap; curriculum records remain owned by Kungen.
## Local guardrails

- Read-only discovery and bounded measurement are the default.
- A catalogue or fake backend is not evidence of physical hardware support.
- Audio/DSP algorithms remain owned by VentuSample.
- No driver/device mutation is delegated to Pytyliki.

## Next implementation gate

1. Audit mapped paths against source, tests, workflows and current feature evidence.
2. Select one end-to-end domain vertical slice and make its canonical service/record the source of truth.
3. Validate contracts and dependency direction in CI.
4. Connect applications and tools to canonical services without duplicating domain behavior.
5. Accept peer contributions individually with provenance and conformance evidence.

“100%” is reserved for acceptance criteria verified against implementation, tests, build, packaging and supported-environment evidence.
