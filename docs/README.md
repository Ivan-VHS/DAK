# Duck documentation

## Controlled architecture

- [Controlled Implosion Standard v1 — Duck](CONTROLLED_IMPLOSION_V1.md) — minimum kernel nucleus, privilege boundaries and recoverable boot evolution.

- [Duck userland vertical slice v1](DUCK_USERLAND_VERTICAL_SLICE_V1.md) — exact Boot → Kernel → DABI64 → Ring 3 → Mora → system-app gates and current host/native maturity boundaries.


## Documentation governance

- [Universal Application Access Policy v1](APPLICATION_ACCESS_POLICY_V1.md) — every application must provide writable application-owned state and workflows.
- [Unified documentation and semantics standard](UNIFIED_DOCUMENTATION_STANDARD.md) — shared terminology, status, evidence and consolidation rules.
- [Documentation application matrix](DOCUMENTATION_APPLICATION_MATRIX_V1.md) — repository-specific source-of-truth boundaries for all ten projects.
- [Documentation control](DOCUMENTATION_CONTROL.md) — DAK-specific publication and review gates.
- [Duck system and ecosystem blueprint v1](DUCK_ECOSYSTEM_SYSTEM_BLUEPRINT_V1.md) — repository/GitHub map, game engine, kernel/runtime/IR, system applications, builds, sites, commits and staged rollout.
- [Machine-readable ecosystem map](../.architecture/duck-ecosystem.v1.json) — ten-repository ownership, integration edges and maturity, validated by its [schema](../.architecture/duck-ecosystem.v1.schema.json).

- [Ivan-VHS ecosystem architecture v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_ECOSYSTEM_ARCHITECTURE_V1.md) — shared ownership, module boundaries, versioned contracts, compatibility and CI rules across the eight repositories.

## Executable implementation

## Current state and evidence

- [DAK Game Engine — Next-Level Subsystem Map v1](DAK_GAME_ENGINE_NEXT_LEVEL_V1.md)
- [DAK Game Runtime Services v1](DAK_GAME_RUNTIME_SERVICES_V1.md) — bounded C17 ECS, 2D scene and skeletal animation, input/network/replay, asset lifecycle, render graph and UI-neutral editor model. — ownership, implementation maturity and acceptance gates for ECS, scene graph, physics, rendering, assets, animation, audio, input, networking, replay, scripting and editor.

- [Executable LCO + Digital Necropolis backend v1](EXECUTABLE_LCO_DN_BACKEND_V1.md) — SQLite observation ledger, content-addressed archive, fixity/restore, loopback API, authenticated cross-repository evidence receipts and research-only SASV evaluation.

## Desktop and host services

- [DAK Desktop](DAK_DESKTOP.md) — host-native Qt shell, application catalogue and browser-reference distinction.
- [Native Mora integration](MORA_INTEGRATION.md) — Qt application, top-level host windows and native-service boundary.
- [Host hardware services v1](DAK_HOST_HARDWARE_V1.md) — host-side GPU, device, controller, audio and inference adapters.
- [DABI64 Desktop Host v1](DABI64_DESKTOP_HOST_V1.md) — versioned host/desktop ABI boundary.
- [Interaction and ergonomics standard](ERGONOMICS_AND_INTERACTION_STANDARD.md) — accessibility, focus, input, privacy and usability evidence.

**What is this?** This page maps the technical documentation maintained in the DAK repository for Duck. It links system components, services, boot evidence and engineering rules.

> **Naming:** the operating-system product is **Duck**; this repository is named **DAK**. See the [Duck naming canon](../federation/DAK_NAMING_CANON.md) for the distinction between user-facing names and compatibility identifiers.

- [System services v1](DAK_SYSTEM_SERVICES_V1.md) — installer, driver runtime, package manager, updates and audit contracts; current decisions remain plan-only until privileged providers exist.
- [Reaper integration](REAPER_INTEGRATION.md) — pinned toolchain and host workbench integration.
- [Reaper/Pytyliki migration program](REAPER_PYTYLIKI_ONLY_MIGRATION_PROGRAM.md) — source ownership and native migration gates.
- [BAV Security Bundle](BAV_SECURITY_BUNDLE_V1.md) — declarative format and planned service boundary; schema validation is not malware scanning or signature verification.

## Ecosystem and release

> **Psychoporter 666 documentation profile v1.0** · Reviewed 2026-11-25 (UTC)

Start with the [project README](../README.md) for the current Stage 1 boot evidence, native Duck host application and release boundary. Read [the repository layout](REPOSITORY_LAYOUT_AND_GOVERNANCE_V1.md), [GitHub governance requirements](GITHUB_GOVERNANCE.md), [pinned dependencies](../DEPENDENCIES.md) and [security policy](../SECURITY.md) before changing repository infrastructure. The [documentation map](INFORMATION_ARCHITECTURE.md) links the full catalogue.

- [Duck brand positioning](BRAND_POSITIONING_V1.md) — product naming, public category and kernel/host communication boundaries.
- [Ivan-VHS Brand, Naming and Market Communication Standard v1](BRAND_MARKET_STANDARD_V1.md) — portfolio naming, terminology, identity, promotion and recognition measurement across six repositories.

## Life Continuity Observatory (LCO)

- [Digital Necropolis service and MORA board v2](DIGITAL_NECROPOLIS_SERVICE_V2.md) — archive registry, digital directives, storage ledger, disclosed persona sandbox, infrastructure and robotics observability.
- [Digital Necropolis archive schema](../schemas/digital-necropolis-archive.v1.schema.json) — digital-estate, asset-provenance, directive and preservation manifest.
- [Digital Necropolis agent schema](../schemas/digital-necropolis-agent.v1.schema.json) — disclosed derivative-agent model with least-privilege capabilities and mandatory sandbox constraints.

- [Crystalline Pact Alpha-Genesis service integration](LIFE_CONTINUITY_OBSERVATORY_SERVICE_V1.md#crystalline-pact-alpha-genesis-integration) — MORA research panels and ethical/backend boundaries.
- [SASV v1 schema](../schemas/crystalline-pact-sasv.v1.schema.json) — machine-readable sample chain, synchronized assays, calibrated evidence and scoped PASS/FAIL/INDETERMINATE verdict.
- [Crystalline Pact concept ontology](https://github.com/Ivan-VHS/Kaskad/blob/main/docs/CRYSTALLINE_PACT_ALPHA_GENESIS_V1.md) — canonical conceptual and research specification.

- [LCO service and MORA information board](LIFE_CONTINUITY_OBSERVATORY_SERVICE_V1.md) — proposed local-first climate-readiness and biological-preservation research dashboard with provenance-aware telemetry, six information panels and explicit evidence maturity.
- [LCO Observation v1 schema](../schemas/lco-observation.v1.schema.json) — non-identifying, versioned observation envelope for synchronized environmental and research measurements.
- [Continuity Archive v1](../schemas/dak.continuity-archive.v1.schema.json) and [archive lifecycle](CONTINUITY_ARCHIVE_SYSTEM_V1.md) — storage metadata, independent replicas, fixity, audit, restore and format migration; does not replace the LCO observation payload.
- [LCO scientific continuity NEXT-10](engineering/next10/lco-scientific-continuity-v1.md) — ten evidence-gated repository-specific stages, dependencies, risks and Known/Inferred/Unknown status.

## Legacy work recovery

- [Legacy work recovery and integration map v1](LEGACY_WORK_RECOVERY_AND_INTEGRATION_V1.md) — recovered concepts and specifications from prior conversation history, canonical owners across all ten repositories, duplicate-prevention rules, unresolved items and staged implementation waves.
- [Machine-readable legacy work register](../ecosystem/legacy-work-register.v1.json) — 39 recovered work items with ownership, state and migration notes.
- [Neutral source recovery intake](../workbench/experimental-lab/UNCLASSIFIED_SOURCE_RECOVERY.md) — unclassified source bundles remain quarantined until original source, requirements, license and provenance are recovered.

## Engineering system

- [Engineering governance v1](ENGINEERING_GOVERNANCE_V1.md) — documentation SSOT, build ownership, file hygiene and release evidence.
- [Architecture Decision Records](adr/README.md) — accepted architectural decisions.
- [Mathematical invariant index](../math/README.md) — traceability for selected algorithms and kernel invariants.
- [Architectural restructuring program](ARCHITECTURAL_RESTRUCTURING_PROGRAM_V1.md) — component boundaries and staged migration plan.

## Engineering system

- [Engineering governance](ENGINEERING_GOVERNANCE_V1.md) — SSOT, file hygiene and verification.
- [Architecture Decision Records](adr/README.md) — accepted ownership decisions.
- [Mathematical invariant index](../math/README.md) — selective algorithm-to-code references.
- [Architectural restructuring](ARCHITECTURAL_RESTRUCTURING_PROGRAM_V1.md) — module boundaries and migration gates.

## Current maturity boundary

[Duck full-system implementation plan](FULL_SYSTEM_IMPLEMENTATION_PLAN.md) defines the ten native OS domains, their dependency order, evidence maturity and ISO release gates. The machine-readable register is [full-system-roadmap.v1.json](../.architecture/full-system-roadmap.v1.json); it is checked by the dedicated CI validator.

## Repository OS and distribution lifecycle

- [Architectural restructuring v1](ARCHITECTURAL_RESTRUCTURING_V1.md) — module ownership, allowed dependency direction, staged extraction and parity gates.

## Text-fragment retention

- [ClipVault v1](CLIPVAULT_V1.md) — Reaper-native kernel, durable-storage, DABI64/IPC and MORA client contracts, including current runtime boundaries.

## System services

- [AETHER-PULSE v1 — opt-in desktop/mobile performance coordination](AETHER_PULSE_ARCHITECTURE_V1.md) — explicit consent, local aggregate metrics, bounded profile recommendations and RMSP-based bilateral sync; architecture/policy only, no release binaries.
- [Duck Mesh Sync Service — RMSP v1](DAK_MESH_SYNC_PROTOCOL_V1.md) — authenticated QUIC-based Desktop/Mobile session replication, causal metadata, durable delta delivery, Global Hive peer admission reuse, conflict policy and mobile offline behavior; specified-only.

[NEXUS System Components and Internal Services v1](NEXUS_SYSTEM_SERVICES_V1.md) is retained as a historical design artifact under its original filename. Its name is not Duck product identity or a new runtime namespace. The operating-system product is named Duck; existing DAK-prefixed paths and machine identifiers remain compatibility names until a versioned migration is approved. Its machine-readable registry is **../catalogs/nexus-system-services.v1.json** and its schema is **../schemas/nexus-system-services.v1.schema.json**.

## Gaming and frame-time architecture

- [DAK GPU Talent Fabric v1](DAK_GPU_TALENT_FABRIC_V1.md) — end-to-end GPU program decoding, extensible talent composition, generation-bound pre-program snapshots, bus-fabric diagnosis, dropout recovery and opt-in neural optimization; architecture specification, native GPU effects remain gated.

- [DAK Game Engine Core v1](DAK_GAME_ENGINE_CORE_V1.md) — executable C17 bounded 2D world/ECS substrate, fixed-step simulation, event/input queues, render/audio intent and Reaper command contract; partial user-space implementation, not the complete Game Runtime.
- [DAK Gaming System Architecture v1](DAK_GAMING_SYSTEM_ARCHITECTURE_V1.md) — Reaper session policy, task-class precedence, frame-time budgets, quiet mode, consent/rollback gates and native implementation boundaries.
- [DAK Game-First Backend Architecture v1](DAK_GAME_FIRST_BACKEND_V1.md) — Hyper-Game P/E scheduling policy, frame/VRAM admission, SignalVault, VWE attestation, versioned contracts and native enforcement gates.
- [Gaming Performance Policy — 66 rules](GAMING_POLICY_66.md) — canonical detection, CPU, memory, graphics, I/O and power/reliability catalogue.

## Federated source projects

[Repository federation](REPOSITORY_FEDERATION.md) documents the four pinned project checkouts, their commit and licence registry, synchronization tool and service boundaries. The machine-readable source registry is [repositories.v1.json](../federation/repositories.v1.json).
- [Reaper OS source ownership audit v1](REAPER_OS_SOURCE_OWNERSHIP_AUDIT_V1.md) — initial inventory of historical OS-specific artifacts in Reaper and the staged migration boundary.

## Desktop and application interfaces

- [Kontexa — standalone host application](KONTEXA_APPLICATION.md) — independent local-first document translation workspace, install/run contract, security boundary and test matrix.
- [Kontexa Cognitive Layer v1](KONTEXA_COGNITIVE_LAYER_V1.md) — motif chronology, heuristic score layer, tension map, counterfactual branches and editorial-decision contract.

- [Kavun Visual Web Search v1](KAVUN_VISUAL_WEB_SEARCH_V1.md) — consent-based reverse visual search, floating result-card behavior, Google Web Detection adapter contract and C11 core status.
- [MORA unified shell specification](DAK_MORA_SHELL_CONSOLIDATED_V1.md) — consolidated desktop composition, warm visual system, catalogue, 55 UX requirements, implementation boundaries and release gates.
- [Duck Desktop](DAK_DESKTOP.md) — native host shell, Duck-owned Reaper-language session policies and interactive HTML demo.
- [Duck Cross-Platform Shell Policy v1](DAK_CROSS_PLATFORM_SHELL_POLICY_V1.md) — Duck-owned desktop/mobile shell contracts, shared MORA adaptation, bounded input/surface/portal rules and reference-runtime verification.
- [Duck native integration](MORA_INTEGRATION.md) — host-native Qt 6 application, top-level windows and native-service boundary.
- [Duck Commons](MORA_COMMONS.md) — local app-discovery hub and catalogue responsibilities.
- [Mora Amber reference](MORA_AMBER_DESIGN_SYSTEM.md) — earlier warm material language; the consolidated MORA specification defines the current visual target.
- [Browser reference preview](../desktop/index.html) — retained browser prototype, not a native compositor.

## Learning and family experience

- [Early mathematics encyclopedia (RU)](EARLY_MATHEMATICS_ENCYCLOPEDIA_RU.md) — family-facing guide from infancy to school entry, including counting, geometry, measurement, patterns, games and safety.
- [Early mathematics experience v1](EARLY_MATHEMATICS_EXPERIENCE_V1.md) — age-flexible product principles, safety rules, activity content contract and cross-repository responsibilities. This is a specification, not a shipped app.

## Native boot and kernel
- [GENREFLOW MIDI admission contract v1](GENREFLOW_MIDI_ADMISSION_V1.md) — bounded offline import policy; no realtime playback, upload or kernel enforcement.

- [Native kernel integrity contracts v1](NATIVE_KERNEL_CORE_V1.md) — immutable verification snapshots, predictive revalidation, exact install completion and unified application byte/memory/sector validation; privileged enforcement remains pending.

- [Bootable Stage 1 image](BOOTABLE_IMAGE.md) — pinned Limine BIOS/UEFI path, image assembly and QEMU checks.
- [Implementation status](IMPLEMENTATION_STATUS.md) — delivered, partial and pending subsystems.
- [ChronoScroll message history v1](CHRONOSCROLL_HISTORY_CONTRACT_V1.md) — keyset pagination, earlier-page merge, deduplication and retry/loading policy; persistence and UI remain separate.
- [Core subsystem MVP](CORE_MVP_V1.md) — Reaper reference contracts and native-enforcement boundary.
- [Duck Atomic Core v1](DAK_ATOMIC_CORE_V1.md) — уплотнённый Reaper-контур правил, паспортов, моделей, предикторов, пяти секторов и обязательного цикла.
- [x86_64 exception handling](X86_64_EXCEPTION_HANDLING.md) — current exception/interrupt progress and remaining work.


## SAMBU Experimental Lab

- [SAMBU Experimental Lab](../workbench/experimental-lab/README.md) — restored internal workbench home, canonical owner map, source-recovery boundaries and machine-readable manifest.
- [SAMBU-era NEXT-10 recovery forecast](engineering/next10/sambu-era-recovery.md) — rolling source, ownership, implementation and verification stages.

## Ecosystem and security

- [Ecosystem integration](ECOSYSTEM_INTEGRATION.md) — peer repositories, source pins and adapters.
- [Kaskad K3 host tool](KASKAD_K3_HOST_TOOL.md) — bounded native CLI included in the Duck release, with exact source and license pins.
- [Reaper neural-service admission policy v1](REAPER_NEURAL_SERVICE_POLICY_V1.md) — bounded user-space workload admission, explicit effects and the kernel-enforcement boundary.
- [DAK Neuro Runtime v1](DAK_NEURO_RUNTIME_V1.md) — bounded host-side CPU tensor, matrix, attention and vision primitives; explicitly separate from the freestanding kernel.
- [Reaper Backend Binding v1](REAPER_BACKEND_BINDING_V1.md) — DAK IPC, service-supervisor, VFS/storage ownership and privileged native-adapter boundary.
- [Repository federation](REPOSITORY_FEDERATION.md) — repository-level integration record.
- [Ecosystem branch consolidation](ECOSYSTEM_BRANCH_CONSOLIDATION_V1.md) — five-repository inventory, PR dependency order, main rulesets and controlled merge procedure.
- [BAV security bundle](BAV_SECURITY_BUNDLE_V1.md) — declarative format and planned security services; schema validation is not scanning or signature verification.
- [Windows compatibility](WINDOWS_COMPATIBILITY.md) and [DAKBridge](DAKBRIDGE.md) — offline inspection and dry-run plans, not target-process execution.

[Duck Extended Terminal](EXTENDED_TERMINAL.md) documents the separate allowlisted user-space command environment, command registry, local configuration, bounded history, extension contract and security boundaries.

## Native workbench

[Native Reaper integration](REAPER_INTEGRATION.md) documents the pinned Reaper toolchain, Duck host CLI and native desktop workbench, bounded execution/AOT operations, and stdio LSP/DAP hand-off.

[Reaper System Runtime policy module](../duckos/services/system_runtime.rpr) defines capability mapping, request-envelope admission, lifecycle and retry policy, bounded log/device-event descriptors, and policy gates for firmware, packages and containers. It does not issue syscalls or replace kernel/HAL providers.

## Desktop optimization

- [Duck Reaper + Pytyliki source inventory](REAPER_PYTYLIKI_SOURCE_INVENTORY.md) — OS/application ownership, executable-source baseline and native migration gates.

## Build and verification

[Preinstalled application suite](PREINSTALLED_APPLICATIONS.md) defines the seven default Duck application roles, their initial capability scope, boundaries and proposed cross-app workflows. The versioned inventory is available as [JSON](../catalogs/preinstalled-applications.v1.json) and validated against its [JSON Schema](../schemas/preinstalled-applications.v1.schema.json).

## Planning and evidence

- [Reaper + Pytyliki-only migration program](REAPER_PYTYLIKI_ONLY_MIGRATION_PROGRAM.md) — 50 dependency-ordered PR slices, source-language boundaries and auto-merge gates.
- [Project evolution ladder](PROJECT_EVOLUTION_LADDER.md) — cumulative evidence gates.
- [Implementation roadmap](IMPLEMENTATION_ROADMAP.md) — staged native implementation.
- [Unified documentation standard](UNIFIED_DOCUMENTATION_STANDARD.md) — terminology, maturity states and evidence rules.
- [Scientific corpus revision standard v1](SCIENTIFIC_CORPUS_REVISION_STANDARD_V1.md) — 20-stage NTSR/КНФ-20 audit, proof/evidence classification, semantic deduplication and controlled compaction.
- [Engineering evolution framework](ENGINEERING_EVOLUTION_FRAMEWORK.md) — completeness and acceptance criteria.

Describe behavior from source, build configuration, schemas, tests and CI. Mark future work as planned; never present a host prototype or a policy contract as native kernel enforcement.

[Duck interaction and ergonomics standard](ERGONOMICS_AND_INTERACTION_STANDARD.md) defines motor, visual, cognitive, keyboard, window, accessibility, error-recovery, latency, privacy and measurement requirements for Mora and native applications.

## Security architecture

[BAV Security Bundle v1](BAV_SECURITY_BUNDLE_V1.md) specifies the signed declarative .bav detection-policy format, trust boundaries, planned scanner/broker/quarantine services, anti-rollback requirements and verification gates. Its [JSON Schema](../schemas/bav-security-bundle.v1.schema.json) validates bundle structure only; it does not verify signatures or scan files.

## Documentation rules

Describe current behavior from the source, build configuration and tests. Mark designs and future work as specified or planned; do not present them as implemented. Keep kernel, boot, driver, runtime, graphics and desktop claims tied to concrete source paths and reproducible verification evidence.

This index is a documentation entry point. It does not itself assert that any particular subsystem is implemented or absent.

## Documentation quality

- [Documentation compression and integrity standard](DOCUMENTATION_COMPRESSION_STANDARD.md) — Preserves commands, contracts, limits, warnings, diagnostics, rollback steps and evidence while removing repetition; required for documentation edits.
- [Documentation control](DOCUMENTATION_CONTROL.md) — repository-specific publication and evidence gates.

## Windows application compatibility

[Windows compatibility foundation](WINDOWS_COMPATIBILITY.md) documents PE inspection, isolated prefix profiles, CLI diagnostics and implementation status against the 66-point specification. [DAKBridge](DAKBRIDGE.md) adds local runtime inventory and structured dry-run plans for compatible backends; neither layer starts a target process.

## Capability completeness standard

[Engineering Evolution and Capability Completeness Standard](ENGINEERING_EVOLUTION_FRAMEWORK.md) — canonical vocabulary, maturity states, measurable acceptance gates, architecture and extension rules, compatibility and release criteria.

## Native boot image

[Bootable stage-0 image](BOOTABLE_IMAGE.md) documents the pinned Limine BIOS/UEFI boot path, freestanding x86_64 ELF, reproducible ISO assembly, QEMU boot checks, third-party notices and current kernel limitations.

## Native implementation planning

- [Cross-repository implementation-gap audit](IMPLEMENTATION_GAP_AUDIT_2026-11-25.md) — first-pass inventory of all five repositories, open PR queue, confirmed implementation gaps and evidence requirements; remaining full PR/Markdown review is tracked in the document.


## Game runtime

- [HopeYouRise / HYR user-space host integration v1](HYR_USER_SPACE_INTEGRATION_V1.md) — host callback ABI, capability gates, frame lifecycle, bounds and maturity.
