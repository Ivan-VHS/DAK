# Pytyliki documentation

## Controlled architecture

- [Controlled Implosion Standard v1](CONTROLLED_IMPLOSION_V1.md) — bounded convergence of read-only profiling, measurements and evidence envelopes.

## Executable implementation

- [CHRONO-SYNAPSE native core v1](CHRONO_SYNAPSE_NATIVE_V1.md) — C17 fixed-point ABI, bounded math, shared Reaper vector and release gates.

- [Executable preservation and SASV kernels v1](EXECUTABLE_PRESERVATION_SASV_V1.md) — C11 fixity manifests and research-sample qualification with explicit non-authorization flags.
- [HopeYouRise Native Provider Boundary v1](HOPE_YOU_RISE_NATIVE_PROVIDER_V1.md) — standalone C11 validators for pipeline identity, render-facing SoA, asset chunk/package ranges and deterministic streaming admission; no GPU execution claimed.
- [Software GPU fallback v1](SOFTWARE_GPU_FALLBACK_V1.md) — CPU-only vector/matrix compute, RGBA8 rasterization, bounded C API and OPlague/Reaper handoff.

> Documentation review: 2026-12-01 · CMake project: 0.8.0 · Core language: C11

## Key pages
- [Pytyliki Core function-first v1](PYTYLIKI_FUNCTION_FIRST_CORE_V1.md) — bounded source functions, explicit effects and intrinsic type checking; bootstrap frontend only.
- [Function-first language NEXT-10](engineering/next10/pytyliki-function-first-language.md) — staged compiler/runtime qualification roadmap.

- [NEXUS system-service boundaries](NEXUS_SYSTEM_SERVICE_BOUNDARIES_V1.md) — service ownership and evidence limits.

The language-specific project README is the entry point for product scope, safety boundaries, supported build environments and first commands. This index maps the implementation documentation and records where claims require source, build, test or CI evidence.

- [Architectural restructuring program v1](ARCHITECTURAL_RESTRUCTURING_PROGRAM_V1.md) — repository-specific module boundaries, dependency direction, migration gates and acceptance criteria.
- [Processor Engineering Workbench v1](PROCESSOR_ENGINEERING_WORKBENCH_V1.md) — proposed open-ended processor target/board/provider model and staged Embedded C application workflow; roadmap, not shipped capability.
- [Embedded C Workbench v1](EMBEDDED_WORKBENCH_V1.md) — implemented project management, imported target descriptors, compiler/linker providers, build reports and GNU map memory accounting; see explicit limits.

## Hardware control

- [Hardware Control v1](HARDWARE_CONTROL_V1.md) — scoped CPU affinity, explicit consent, OS capability checks and restoration guarantees.

## Environmental measurement research

- [AETHER-PULSE measurement bridge v1](AETHER_PULSE_MEASUREMENT_BRIDGE_V1.md) — proposed caller-owned export boundary for explicit local measurements; no background polling or remote telemetry.

- [Digital Necropolis preservation kernels v2](DIGITAL_NECROPOLIS_PRESERVATION_KERNELS_V2.md) — bounded native integrity, hashing, manifest, replica, migration, restoration and facility-measurement support.

- [Crystalline Pact SASV measurement extension](ENVIRONMENTAL_TELEMETRY_LCO_V1.md#crystalline-pact-alpha-genesis-measurement-extension) — bounded water-assay synchronization and reproducible numeric evidence; central ontology: [Kaskad CP v1](https://github.com/Ivan-VHS/Kaskad/blob/main/docs/CRYSTALLINE_PACT_ALPHA_GENESIS_V1.md).

- [LCO environmental telemetry and measurement kernels](ENVIRONMENTAL_TELEMETRY_LCO_V1.md) — proposed bounded numeric pipeline for synchronized sensor/laboratory records, thermal profiles, water assays, low-light modalities and growth series.
- [Native Observation Frame v1](../schemas/pytyliki.observation-frame.v1.schema.json) and [contract](NATIVE_OBSERVATION_CONTRACTS_V1.md) — bounded read-only measurement frame with clock uncertainty, units, calibration, buffer ownership and resource limits.
- [LCO scientific continuity NEXT-10](engineering/next10/lco-scientific-continuity-v1.md) — ten evidence-gated repository-specific stages, dependencies, risks and Known/Inferred/Unknown status.

## Engineering governance

- [Engineering governance v1](ENGINEERING_GOVERNANCE_V1.md) — source of truth, CMake/CTest and file policy.
- [Architecture Decision Records](adr/README.md) — accepted boundaries for native ownership and ABI.
- [Mathematical traceability](../math/README.md) — selective algorithm-to-code references.

## Engineering governance

- [Engineering governance v1](ENGINEERING_GOVERNANCE_V1.md) — source of truth, CMake/CTest and file policy.
- [Architecture Decision Records](adr/README.md) — native ownership and ABI boundaries.
- [Mathematical traceability](../math/README.md) — selected numerical and graph invariants.
- [Architectural restructuring](ARCHITECTURAL_RESTRUCTURING_PROGRAM_V1.md) — module isolation and migration gates.

## Maturity and evidence

Use `DONE`, `PARTIAL`, `STUB`, `MISSING` and `DEPRECATED` as implementation states, not promotional labels. A `DONE` claim requires shipped source plus relevant verification; a reference contract or roadmap item is not enough. Keep fake/test hardware backends, analysis-only numeric kernels, platform-specific builds and opt-in native loading visibly scoped. The root README provides the concise capability summary; focused contracts remain authoritative for details.

- [Brand positioning and market communication](BRAND_POSITIONING_V1.md) — audience, product promise, naming and evidence-led promotion.


- [Memory Insights](MEMORY_INSIGHTS.md) — read-only host CPU, RAM, swap, load and pressure analysis.
- [File Integrity and integrated Workbench capabilities](WORKBENCH_CAPABILITIES_V1.md) — eight functional application surfaces and 96 new stable capability IDs.
- [Machine-readable Workbench capability catalogue](../catalogs/workbench-capabilities.v1.json) — implementation maturity, canonical owner and effect policy for each capability.

## Start here

- [First steps](ONBOARDING.md) — configure a clean build, run the CLI and interpret a local diagnostic session.
- [Feature matrix](FEATURES.md) — delivered behavior, partial surfaces and explicit non-goals.
- [Architecture](ARCHITECTURE.md) — module ownership, data flow and dependency boundaries.
- [Security and trust boundaries](SECURITY_AND_TRUST_BOUNDARIES.md) — read-only operation, untrusted input and resource limits.

## Native interface and contracts

- [Pytyliki Spec v1.0](SPEC-PYTYLIKI-v1.0.md) — target, ABI, layout, address-domain and memory rules.
- [KREMNIY v1](KREMNIY-v1.md) — low-level hardware profile and maturity boundary.
- [Report envelope](REPORT_ENVELOPE.md) — versioned JSON report and evidence metadata.
- [Diagnostics C ABI v1](DIAGNOSTICS_C_ABI_V1.md) — caller-owned buffers and ABI constraints.
- [Memory arena](MEMORY_ARENA.md) — bounded allocation primitives.
- [QCS native inspection](QCS_NATIVE.md) — static syntax checks.
- [Iron Syntax v2](IRON_SYNTAX_V2.md) — phone-keyboard-friendly ASCII record language; v1 punctuation format is deprecated.
- [Programming mechanisms vocabulary v1](PROGRAMMING_MECHANISMS_V1.md) — Reaper-owned exact metadata labels mirrored for static inspection and documentation.
- [Report envelope](REPORT_ENVELOPE.md) — versioned output and evidence metadata.
- [Diagnostics C ABI v1](DIAGNOSTICS_C_ABI_V1.md) — caller-buffer interface and ABI boundaries.
- [Embedded C](EMBEDDED_C.md) — reference MCU profiles and simulated hardware descriptions.
- [Virtual MCU programmer v1](EMBEDDED_VIRTUAL_PROGRAMMER_V1.md) — bounded C11 Flash model, protected regions, page writes and read-back verification.
- [100 low-level rules](PYTYLIKI_LOW_LEVEL_100_RULES.md) — implementation mapping, target contracts, maturity and verification boundaries.
- [Pytyliki / KREMNIY Spec v1](SPEC_PYTYLIKI_V1.md)
- [KREMNIY v1 quick start](KREMNIY_QUICKSTART.md) — build, run `.ptl` fixtures and inspect the deterministic ELF64 probe.
- [Native hardware frameworks v1](NATIVE_HARDWARE_FRAMEWORKS_V1.md) — twenty named framework contracts, shared C11 reference API, fake-backend tests, hardware safety boundaries and Pytyliki migration gates.
- [Hardware rule engine](HARDWARE_RULE_ENGINE.md) — evidence-backed hardware findings and explicit action boundaries.
- [Reaper integration](REAPER_INTEGRATION.md) — current pinned CI policy integration and its boundaries.
- [Reaper Backend Binding v1](REAPER_BACKEND_BINDING_V1.md) — Pytyliki native-provider role, C ABI/DABI64 boundary and host-issued capability requirements.
- [Reaper Stream Native Primitives v1](REAPER_STREAM_NATIVE_PRIMITIVES_V1.md) — target bounded C11 kernels for stream processing, numerical stability and weighted projection; specified only.
- [Reaper native execution target v1](REAPER_NATIVE_EXECUTION_TARGET_V1.md) — specified future verified-IR/native-ABI boundary; not a shipped Reaper compiler backend.
- [Reaper + Pytyliki native implementation target](REAPER_PYTYLIKI_ONLY_TARGET.md) — Pytyliki ownership, current bootstrap baseline and native-language retirement gates.

## Browse by topic

- [Architecture and contracts](clusters/architecture.md)
- [Processor and computational labs](clusters/processor-labs.md)
- [Quality and evidence](clusters/quality-evidence.md)
- [UI and visual system](clusters/ui-visual.md)
- [Integrations and federation](clusters/federation.md)
- [Planning and governance](clusters/governance-planning.md)

## Documentation rule

- [Unified Documentation and Semantics Standard](UNIFIED_DOCUMENTATION_STANDARD.md)
- [Engineering evolution framework](ENGINEERING_EVOLUTION_FRAMEWORK.md)
- [Repository evolution directives](REPOSITORY_EVOLUTION_DIRECTIVES.md)

## Documentation quality

- [Documentation compression and integrity standard](DOCUMENTATION_COMPRESSION_STANDARD.md) — Preserves commands, contracts, limits, warnings, diagnostics, rollback steps and evidence while removing repetition; required for documentation edits.
- [Documentation control](DOCUMENTATION_CONTROL.md) — repository-specific publication and evidence gates.

## Evidence and maturity

Describe behavior from source, build configuration, schemas, tests and CI evidence. Processor discovery is read-only; benchmark values are local measurements. Embedded register and memory models use a fake/test backend unless a separately qualified physical implementation is explicitly present. The native C ABI is opt-in and requires an explicitly selected trusted library.

**The index is navigation, not proof of implementation.** Mark partial, simulated and planned capabilities accordingly.

## Repository structure

- [Repository structure profile](REPOSITORY_STRUCTURE_PROFILE.md) — maps the shared standard to the C11/CMake source, ABI, fixtures and CTest layout.
- [Five development directions — Pytyliki adaptation](FIVE_DIRECTIONS_ADAPTED.md) — processor workstation, read-only device evidence, native ABI, platform diagnostics and hardware boundaries.
- [Reaper Flow Contract v1](FLOW_CONTRACT_V1.md) — bounded native validation of typed flow plans, ownership, effects and resource budgets.

- [system_array syntax v2](SYSTEM_ARRAY_SYNTAX.md) — one canonical mobile-friendly directive spelling.

- [QCS source syntax v2](QCS_SOURCE_SYNTAX_V2.md) — ASCII keyword frames, simple attributes and mobile-friendly examples.

## Repository reorganization

- [Repository-specific reorganization plan](REPOSITORY_REORGANIZATION_PLAN.md) — concrete migration priorities, canonical paths, safety boundaries and acceptance checks.
