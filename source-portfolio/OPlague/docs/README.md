# OPlague documentation

## Documentation governance

- [Unified documentation standard](UNIFIED_DOCUMENTATION_STANDARD.md) — shared vocabulary, evidence and consolidation rules.
- [Documentation control](DOCUMENTATION_CONTROL.md) — OPlague-specific safety, evidence and localization gates.
- [Compression and integrity](DOCUMENTATION_COMPRESSION_STANDARD.md) — lossless documentation maintenance.


## Executable implementation

- [Software GPU fallback evidence v1](SOFTWARE_GPU_FALLBACK_V1.md) — read-only validation of Pytyliki CPU-backend reports; no physical-device or driver-control claims.
- [OPL software GPU audit example](../examples/softgpu/inspect_report.opl) — source-level read-only verification of the Pytyliki report.

- [Executable sensor and replica evidence v1](EXECUTABLE_SENSOR_REPLICA_EVIDENCE_V1.md) — read-only Rust sensor assessment and replica-fixity comparison.



- [Architectural restructuring program v1](ARCHITECTURAL_RESTRUCTURING_PROGRAM_V1.md) — repository-specific module boundaries, dependency direction, migration gates and acceptance criteria.
- [Module-boundary registry](../.architecture/module-boundaries.v1.json) — separated inspection/inventory modules and remaining desktop/tooling hotspots.
- [Inspection language and workbench architecture](INSPECTION_LANGUAGE_AND_WORKBENCH.md) — proposed OPQ plan language, typed effects, OPIR and the existing desktop workbench integration; not yet implemented.

## Device Evidence Workbench

- [Device Evidence Workbench](DEVICE_EVIDENCE_WORKBENCH_V1.md) — eight adapted stages from device inventory to evidence-based recovery.
- [Machine-readable capability adoption map](../ecosystem/legacy-work-adoption.v1.json) — internal source provenance, canonical owner and evidence maturity.

## Environmental sensor evidence

- [AETHER-PULSE device evidence boundary v1](AETHER_PULSE_DEVICE_EVIDENCE_BOUNDARY_V1.md) — read-only capability inventory only; no sensor collection, driver control or presence inference.

- [Digital Necropolis infrastructure evidence v2](DIGITAL_NECROPOLIS_INFRASTRUCTURE_EVIDENCE_V2.md) — read-only inventory/evidence for storage, network, optical transceivers, facility sensors, power and robotics hardware.

- [Crystalline Pact sensor evidence](ENVIRONMENTAL_SENSOR_EVIDENCE_LCO_V1.md#crystalline-pact-sensor-evidence-profile) — read-only evidence for low-light, thermal, water-analysis and spectroscopy instruments; central ontology: [Kaskad CP v1](https://github.com/Ivan-VHS/Kaskad/blob/main/docs/CRYSTALLINE_PACT_ALPHA_GENESIS_V1.md).

- [LCO environmental sensor evidence profile](ENVIRONMENTAL_SENSOR_EVIDENCE_LCO_V1.md) — read-only inspection of environmental instrumentation and driver/package provenance; preserves the no-install/no-flash boundary.

## 🧸 Kids’ Corner

**What is this?** This page is a map of OPlague’s guides. It points to pages about features, architecture, file formats and safety.

**How do I use it?** Choose one topic, open its link, and read that page before using a tool. Start with the project README for the big picture.

**Remember:** A candidate match is not proof that a driver is safe or compatible. The pages describe inspection, not installation.

**Little dictionary:** index = a table of contents; evidence = information we can check; limit = what a tool does not do.


**Documentation baseline:** 2026-11-26 · **Project status:** development / Windows-first read-only workbench.

[English README](../README.md) · [Українська](../README.uk.md) · [Русский](../README.ru.md) · [简体中文](../README.zh-CN.md)

- [Source decomposition v1](SOURCE_DECOMPOSITION_V1.md) — Rust diagnostics ABI module split and read-only workbench ownership boundaries.
- [OPL Language v1](OPL_LANGUAGE_V1.md) — grammar, types, typed IR, CLI, artifact fields and execution boundaries.
- [OPL Language roadmap](OPL_LANGUAGE_ROADMAP.md) — staged PE, driver-package, configuration, tooling and native-backend evolution.
- [OPL / OPQ language evolution v2 proposal](OPL_LANGUAGE_EVOLUTION_V2_PROPOSAL.md) — safe adaptation of workflow constructs to declarative, read-only inspection; no OPL v1 syntax change.
- [OPL v1 design](superpowers/specs/2026-12-02-opl-language-design.md) — architecture decisions and acceptance criteria.
- [OPL v1 implementation plan](superpowers/plans/2026-12-02-opl-language-v1.md) — task/file map, interfaces and verification gates.

## Implementation status

- [Repository OS adapter v1](REPOSITORY_OS_ADAPTER_V1.md) — UDRV/INF/ZIP/PE evidence mapping, integrity versus authenticity, exact-ID candidate boundaries and no-install invariants.
- [Repository OS evidence schema](../schemas/oplage.repository-os-evidence.v1.schema.json) — versioned read-only driver-package evidence envelope.

- [Pulse inspection policy v1](PULSE_INSPECTION_POLICY_V1.md) — exact read-only capability allowlists and UDRV-aligned budget limits.
- [Core references

- [Early math pack security contract](EARLY_MATH_PACK_SECURITY.md) — read-only limits for declarative activity packs.
- [NTSR / КНФ-20 scientific corpus review](https://github.com/Ivan-VHS/DAK/blob/main/docs/SCIENTIFIC_CORPUS_REVISION_STANDARD_V1.md) — terminology, provenance, reproducibility and claim calibration for device compatibility, driver metadata, security and telemetry (dependency: DAK #282).

- [Early Mathematics Content Assurance v1](EARLY_MATHEMATICS_CONTENT_ASSURANCE_V1.md) — proposed bounded, read-only inspection profile for declarative educational content packs.

- [Feature matrix](FEATURES.md) — implemented inspection and reporting capabilities.
- [Architecture](ARCHITECTURE.md) — bounded evidence flow and trust boundaries.
- [UDRV format v1](UDRV_FORMAT_V1.md) — package manifest and resource constraints.
- [Device compatibility graph](DEVICE_COMPATIBILITY_GRAPH.md) — exact-ID candidate semantics.
- [Rollback evidence v1](ROLLBACK_EVIDENCE_V1.md) — verify archived driver bytes against a baseline snapshot without modifying the system.
- [Authenticode](AUTHENTICODE.md) — selected-file signature metadata boundary.
- [GPU telemetry bridge v1](GPU_TELEMETRY_BRIDGE_V1.md) — read-only snapshot contract.
- [Federated integration](FEDERATED_INTEGRATION.md) — Reaper and Pytyliki interfaces.
- [Reaper Backend Binding v1](REAPER_BACKEND_BINDING_V1.md) — local diagnostics adapter, read-only evidence and transaction boundary.
- [Release](RELEASE.md) — draft publication workflow and checksum limits.
- [Security](../SECURITY.md) — static repository assurance and disclosure.

- [Reaper + Pytyliki migration inventory](REAPER_PYTYLIKI_MIGRATION.md) — component ownership, source baseline, safety rules and acceptance gates.

## Browse by topic

- [Device, driver and package inspection](clusters/device-driver-inspection.md)
- [Security, safety and evidence](clusters/security-evidence.md)
- [Architecture and system contracts](clusters/architecture-systems.md)
- [UI and workbench visuals](clusters/ui-workbench.md)
- [Integration and federation](clusters/integration-federation.md)
- [Governance and planning](clusters/governance-planning.md)

## Operational references

- [UDRV format v1](UDRV_FORMAT_V1.md) — bounded manifest and payload-integrity inspection.
- [Device compatibility graph](DEVICE_COMPATIBILITY_GRAPH.md) — exact-ID candidate relationships, not certification.
- [Reaper runtime integration](REAPER_RUNTIME_INTEGRATION.md) — versioned snapshot and telemetry policy boundaries.
- [Drive Lens evidence ledger](DRIVE_LENS_EVIDENCE_LEDGER.md)
- [Hardware ID lint](HARDWARE_ID_LINT.md)
- [Quality remediation standard](QUALITY_REMEDIATION_STANDARD.md) · [Quality repeatability native](QUALITY_REPEATABILITY_NATIVE.md)

## Contribution and security

Read-only inspection is not installation or remediation. Hardware-ID matches are candidates, metadata checks are not certifications, SHA-256 is not a signature, and a static repository scanner is not endpoint protection.

## Repository structure

- [Repository structure profile](REPOSITORY_STRUCTURE_PROFILE.md) — maps the standard to the Python workbench, Rust crates, inspection tools, schemas and evidence tests.

## Documentation quality

- [Documentation compression and integrity standard](DOCUMENTATION_COMPRESSION_STANDARD.md) — Preserves commands, contracts, limits, warnings, diagnostics, rollback steps and evidence while removing repetition; required for documentation edits.
- [Documentation control](DOCUMENTATION_CONTROL.md) — repository-specific publication and evidence gates.

## Repository reorganization

- [Repository-specific reorganization plan](REPOSITORY_REORGANIZATION_PLAN.md) — concrete migration priorities, canonical paths, safety boundaries and acceptance checks.
