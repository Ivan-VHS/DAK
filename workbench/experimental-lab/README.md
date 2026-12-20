# SAMBU Experimental Lab

**Role:** internal recovery and integration workbench inside DAK  
**Canonical path:** `workbench/experimental-lab/`  
**Current maturity:** recovery scaffold; original internal source not recovered  
**Identity boundary:** this is not a separate repository or a second OS/application platform. It remains distinct from the SAM merge-policy application.

## Purpose

The lab takes recovered requirements, code and data and routes each capability to one current canonical application. The old project boundaries are retired; the new applications own the user-facing experience and implementation.

## Current application map

| Current application | Canonical owner | Integrated capability domain |
|---|---|---|
| Mora System Control Center / DAK platform | DAK | OS foundation, boot/runtime evidence, system services and native app integration |
| Reaper | Reaper | Language, compiler, diagnostics, editor services, debugging and policy |
| Pytyliki Workbench | Pytyliki | Process Observatory, File Integrity, Memory Insights, IPC/Network Lab and system diagnostics |
| OPlague Device Evidence Workbench | OPlague | Device inventory, driver/package evidence, compatibility, snapshots and recovery evidence |
| CRATE Studio | VentuSample | Source crates, chopping, groove, drums, loops, offline DSP, routing and audio packs |
| SAM | SAM | Merge-policy evaluation, queue eligibility and audit receipts |
| Kaskad | Kaskad | Mathematical research, proofs and computational evidence |
| Ynifed | Ynifed | Typed archive, data exchange and federation contracts |
| MEMENTO | MEMENTO | Local-first tasks, context, persistence and recovery |
| KUNGEN | Kungen | Karate curriculum, practice methodology and its own product identity |

## Recovery registers

- [39-work-item migration register](../../ecosystem/legacy-work-register.v1.json) — owner, state and migration evidence.
- [Neutral source recovery intake](UNCLASSIFIED_SOURCE_RECOVERY.md) — five unidentified bundles, kept out of the active app catalogue.
- [Machine-readable intake](recovery-intake.v1.json) — neutral bundle IDs and required source evidence.
- [NEXT-10 recovery plan](../../docs/engineering/next10/sambu-era-recovery.md) — implementation and CI gates.

The old names are not exposed as applications, UI entries, executable commands or module names. Minimum historical aliases remain only in internal provenance fields so reviewers can establish where recovered requirements came from.

## Admission and migration rules

1. Recover original code, specifications, tests, license and authorship before claiming a clone.
2. Break recovered projects into capabilities and route each capability to exactly one current application.
3. Reuse current source when it already implements the behavior; avoid parallel frameworks.
4. Adapt contracts, APIs and user experience to the destination application.
5. Keep `implemented`, `partial`, `planned`, `blocked` and `unresolved` distinct.
6. Do not turn catalogue rows or stage labels into enabled buttons.
7. Keep privileged and destructive behavior disabled unless the owning application has its own explicit authorization and recovery contract.
8. Require focused tests and exact-head CI before promoting maturity.

## Completed integration slices in review

- **Pytyliki Workbench:** read-only file comparison is embedded in File Integrity; a 96-ID capability catalogue routes the remaining recovery functions to eight application surfaces, with planned capabilities disabled.
- **Reaper:** diagnostics and editor services are reconciled; bounded delimiter quick fixes now have source and regression tests.
- **OPlague:** device/driver evidence is mapped to the current inventory, package, compatibility, registry, telemetry, plan and recovery modules.
- **VentuSample:** the CRATE Studio roadmap maps current sample, groove, DSP, routing, plugin, CineForge and pack source to one audio application.
- **DAK:** neutral recovery intake is available for unresolved source bundles.

These are review-branch changes, not claims of merged production releases. The original internal SAMBU source and the five unclassified bundles remain unresolved until their source artifacts are available.
