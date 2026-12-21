# DAK documentation

The root [README](../README.md) is the system entry point. It separates the kernel boot foundation, Reaper policy contracts, host-native applications and the federated source payload. The [visual gallery](../README.md#mora-and-ecosystem-ui-gallery) distinguishes legacy browser-preview images from peer workbench screenshots; it explicitly does not present those images as captures of the newer native Mora shell.

## Current state and evidence

- [DAK Game Engine — Next-Level Subsystem Map v1](DAK_GAME_ENGINE_NEXT_LEVEL_V1.md)
- [DAK Game Runtime Services v1](DAK_GAME_RUNTIME_SERVICES_V1.md) — bounded C17 ECS, 2D scene and skeletal animation, input/network/replay, asset lifecycle, render graph and UI-neutral editor model. — ownership, implementation maturity and acceptance gates for ECS, scene graph, physics, rendering, assets, animation, audio, input, networking, replay, scripting and editor.

- [Executable LCO + Digital Necropolis backend v1](EXECUTABLE_LCO_DN_BACKEND_V1.md) — including authenticated cross-repository evidence receipts. — SQLite archive, provenance/fixity, loopback API, observation ledger and scoped SASV evaluation.

## Boot and kernel

- [Bootable Stage 1 image](BOOTABLE_IMAGE.md) — firmware paths, image build, QEMU BIOS/UEFI checks and present kernel limits.
- [Boot tooling](../boot/README.md) — build/test scripts and pinned bootloader toolchain.
- [Native kernel contracts](NATIVE_KERNEL_CORE_V1.md) — current native contract scope and enforcement gaps.
- [x86-64 exception handling](X86_64_EXCEPTION_HANDLING.md) — IDT and exception-entry progress.
- [Mathematical invariants](../math/README.md) — selected kernel and computational invariants.

## Desktop and host services

- [DAK Desktop](DAK_DESKTOP.md) — host-native Qt shell, application catalogue and browser-reference distinction.
- [Native Mora integration](MORA_INTEGRATION.md) — Qt application, top-level host windows and native-service boundary.
- [Host hardware services v1](DAK_HOST_HARDWARE_V1.md) — host-side GPU, device, controller, audio and inference adapters.
- [DABI64 Desktop Host v1](DABI64_DESKTOP_HOST_V1.md) — versioned host/desktop ABI boundary.
- [Interaction and ergonomics standard](ERGONOMICS_AND_INTERACTION_STANDARD.md) — accessibility, focus, input, privacy and usability evidence.

## Reaper policy and native system services

- [System services v1](DAK_SYSTEM_SERVICES_V1.md) — installer, driver runtime, package manager, updates and audit contracts; current decisions remain plan-only until privileged providers exist.
- [Reaper integration](REAPER_INTEGRATION.md) — pinned toolchain and host workbench integration.
- [Reaper/Pytyliki migration program](REAPER_PYTYLIKI_ONLY_MIGRATION_PROGRAM.md) — source ownership and native migration gates.
- [BAV Security Bundle](BAV_SECURITY_BUNDLE_V1.md) — declarative format and planned service boundary; schema validation is not malware scanning or signature verification.

## Ecosystem and release

- [Repository federation](REPOSITORY_FEDERATION.md) — pinned peer repositories, licenses and synchronization boundaries.
- [Ecosystem integration](ECOSYSTEM_INTEGRATION.md) — inter-project interfaces and maturity.
- [Release edition](RELEASE_EDITION.md) — packaged source, host tools, reproducible build evidence and preview limits.
- [Licensing status](LICENSING_STATUS.md) — no root-level DAK license grant; peer projects retain independent licenses.
- [Dependencies](../DEPENDENCIES.md) — host toolchain and pinned inputs.

- [LCO service and MORA information board](LIFE_CONTINUITY_OBSERVATORY_SERVICE_V1.md) — proposed local-first climate-readiness and biological-preservation research dashboard with provenance-aware telemetry, six information panels and explicit evidence maturity.
- [LCO Observation v1 schema](../schemas/lco-observation.v1.schema.json) — non-identifying, versioned observation envelope for synchronized environmental and research measurements.
- [Continuity Archive v1](../schemas/dak.continuity-archive.v1.schema.json) and [archive lifecycle](CONTINUITY_ARCHIVE_SYSTEM_V1.md) — storage metadata, independent replicas, fixity, audit, restore and format migration; does not replace the LCO observation payload.
- [LCO scientific continuity NEXT-10](engineering/next10/lco-scientific-continuity-v1.md) — ten evidence-gated repository-specific stages, dependencies, risks and Known/Inferred/Unknown status.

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

[Duck Full System implementation plan](FULL_SYSTEM_IMPLEMENTATION_PLAN.md) defines the ten native OS domains, their dependency order, evidence maturity and ISO release gates. The machine-readable register is [full-system-roadmap.v1.json](../.architecture/full-system-roadmap.v1.json); it is checked by the dedicated CI validator.

## Reaper OS dependency graphs

- [Desktop ↔ Mobile and package-repository dependency graphs v1](REAPER_OS_DEPENDENCY_GRAPHS_V1.md) — runtime peer flows, package DAG, repository-source roles, WAL-before-publication, offline replay, power-aware offload and extension isolation.

## Repository OS and distribution lifecycle

- [Architectural restructuring v1](ARCHITECTURAL_RESTRUCTURING_V1.md) — module ownership, allowed dependency direction, staged extraction and parity gates.

## Local interaction and motion resonance

- [CHRONO-SYNAPSE platform integration v1](../mobile-dak/CHRONO_SYNAPSE_PLATFORM_V1.md) — explicit foreground Android accelerometer/gyroscope capture, bounded in-memory retention and desktop/peer integration gates.

## System services

- [AETHER-PULSE v1 — opt-in desktop/mobile performance coordination](AETHER_PULSE_ARCHITECTURE_V1.md) — explicit consent, local aggregate metrics, bounded profile recommendations and RMSP-based bilateral sync; architecture/policy only, no release binaries.
- [DAK Mesh Sync Service — RMSP v1](DAK_MESH_SYNC_PROTOCOL_V1.md) — authenticated QUIC-based Desktop/Mobile session replication, causal metadata, durable delta delivery, Global Hive peer admission reuse, conflict policy and mobile offline behavior; specified-only.

[NEXUS System Components and Internal Services v1](NEXUS_SYSTEM_SERVICES_V1.md) is retained as a historical design artifact under its original filename. Its name is not DAK product identity or a new runtime namespace. New product contracts use DAK naming. Its machine-readable registry is **../catalogs/nexus-system-services.v1.json** and its schema is **../schemas/nexus-system-services.v1.schema.json**.

## Gaming and frame-time architecture

- [DAK Game Engine Core v1](DAK_GAME_ENGINE_CORE_V1.md) — executable C17 bounded 2D world/ECS substrate, fixed-step simulation, event/input queues, render/audio intent and Reaper command contract; partial user-space implementation, not the complete Game Runtime.
- [DAK → HopeYouRise Render Snapshot Bridge v1](DAK_HOPE_YOU_RISE_BRIDGE_V1.md) — generation-safe, deterministic Q16.16 SoA projection from the authoritative DAK world into Reaper/HopeYouRise render data; C17 bridge only, no GPU effects.
- [DAK Gaming System Architecture v1](DAK_GAMING_SYSTEM_ARCHITECTURE_V1.md) — Reaper session policy, task-class precedence, frame-time budgets, quiet mode, consent/rollback gates and native implementation boundaries.
- [DAK Game-First Backend Architecture v1](DAK_GAME_FIRST_BACKEND_V1.md) — Hyper-Game P/E scheduling policy, frame/VRAM admission, SignalVault, VWE attestation, versioned contracts and native enforcement gates.
- [Gaming Performance Policy — 66 rules](GAMING_POLICY_66.md) — canonical detection, CPU, memory, graphics, I/O and power/reliability catalogue.

## Federated source projects

[Repository federation](REPOSITORY_FEDERATION.md) documents the four pinned project checkouts, their commit and licence registry, synchronization tool and service boundaries. The machine-readable source registry is [repositories.v1.json](../federation/repositories.v1.json).
## Desktop and application interfaces

- [DAK Desktop](DAK_DESKTOP.md) — native host shell, Reaper session policies and interactive HTML demo.
- [DAK native integration](MORA_INTEGRATION.md) — host-native Qt 6 application, top-level windows and native-service boundary.
- [DAK Commons](MORA_COMMONS.md) — local app-discovery hub and catalogue responsibilities.
- [DAK design system](../MORA_DESIGN_SYSTEM.md) — versioned interface tokens and visual language.
- [Visual asset and screenshot audit (2026-12)](VISUAL_ASSET_AUDIT_2026-12.md) — asset inventory, runtime blockers and the evidence-gated capture plan.
- [Browser reference preview](../mora/index.html) — retained browser prototype, not a native compositor.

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
- [DAK Atomic Core v1](DAK_ATOMIC_CORE_V1.md) — уплотнённый Reaper-контур правил, паспортов, моделей, предикторов, пяти секторов и обязательного цикла.
- [x86_64 exception handling](X86_64_EXCEPTION_HANDLING.md) — current exception/interrupt progress and remaining work.

## Ecosystem and security

- [Ecosystem integration](ECOSYSTEM_INTEGRATION.md) — peer repositories, source pins and adapters.
- [Kaskad K3 host tool](KASKAD_K3_HOST_TOOL.md) — bounded native CLI included in the DAK release, with exact source and license pins.
- [Reaper neural-service admission policy v1](REAPER_NEURAL_SERVICE_POLICY_V1.md) — bounded user-space workload admission, explicit effects and the kernel-enforcement boundary.
- [Reaper Backend Binding v1](REAPER_BACKEND_BINDING_V1.md) — DuckOS IPC, service-supervisor, VFS/storage ownership and privileged native-adapter boundary.
- [Repository federation](REPOSITORY_FEDERATION.md) — repository-level integration record.
- [Ecosystem branch consolidation](ECOSYSTEM_BRANCH_CONSOLIDATION_V1.md) — five-repository inventory, PR dependency order, main rulesets and controlled merge procedure.
- [BAV security bundle](BAV_SECURITY_BUNDLE_V1.md) — declarative format and planned security services; schema validation is not scanning or signature verification.
- [Windows compatibility](WINDOWS_COMPATIBILITY.md) and [DAKBridge](DAKBRIDGE.md) — offline inspection and dry-run plans, not target-process execution.

[DAK Extended Terminal](EXTENDED_TERMINAL.md) documents the separate allowlisted user-space command environment, command registry, local configuration, bounded history, extension contract and security boundaries.

## Native workbench

[Native Reaper integration](REAPER_INTEGRATION.md) documents the pinned Reaper toolchain, DuckOS CLI and native desktop workbench, bounded execution/AOT operations, and stdio LSP/DAP hand-off.

[Reaper System Runtime policy module](../duckos/services/system_runtime.rpr) defines capability mapping, request-envelope admission, lifecycle and retry policy, bounded log/device-event descriptors, and policy gates for firmware, packages and containers. It does not issue syscalls or replace kernel/HAL providers.

## Desktop optimization

- [DAK Reaper + Pytyliki source inventory](REAPER_PYTYLIKI_SOURCE_INVENTORY.md) — OS/application ownership, executable-source baseline and native migration gates.

## Build and verification

[Preinstalled application suite](PREINSTALLED_APPLICATIONS.md) defines the seven default DAK application roles, their initial capability scope, boundaries and proposed cross-app workflows. The versioned inventory is available as [JSON](../catalogs/preinstalled-applications.v1.json) and validated against its [JSON Schema](../schemas/preinstalled-applications.v1.schema.json).

## Planning and evidence

- [Reaper + Pytyliki-only migration program](REAPER_PYTYLIKI_ONLY_MIGRATION_PROGRAM.md) — 50 dependency-ordered PR slices, source-language boundaries and auto-merge gates.
- [Project evolution ladder](PROJECT_EVOLUTION_LADDER.md) — cumulative evidence gates.
- [Implementation roadmap](IMPLEMENTATION_ROADMAP.md) — staged native implementation.
- [Unified documentation standard](UNIFIED_DOCUMENTATION_STANDARD.md) — terminology, maturity states and evidence rules.
- [Scientific corpus revision standard v1](SCIENTIFIC_CORPUS_REVISION_STANDARD_V1.md) — 20-stage NTSR/КНФ-20 audit, proof/evidence classification, semantic deduplication and controlled compaction.
- [Engineering evolution framework](ENGINEERING_EVOLUTION_FRAMEWORK.md) — completeness and acceptance criteria.

Describe behavior from source, build configuration, schemas, tests and CI. Mark future work as planned; never present a host prototype or a policy contract as native kernel enforcement.

[DAK interaction and ergonomics standard](ERGONOMICS_AND_INTERACTION_STANDARD.md) defines motor, visual, cognitive, keyboard, window, accessibility, error-recovery, latency, privacy and measurement requirements for Mora and native applications.

## Security architecture

[BAV Security Bundle v1](BAV_SECURITY_BUNDLE_V1.md) specifies the signed declarative .bav detection-policy format, trust boundaries, planned scanner/broker/quarantine services, anti-rollback requirements and verification gates. Its [JSON Schema](../schemas/bav-security-bundle.v1.schema.json) validates bundle structure only; it does not verify signatures or scan files.

## Documentation rules

Describe current behavior from the source, build configuration and tests. Mark designs and future work as specified or planned; do not present them as implemented. Keep kernel, boot, driver, runtime, graphics and desktop claims tied to concrete source paths and reproducible verification evidence.

This index is a documentation entry point. It does not itself assert that any particular subsystem is implemented or absent.

## Windows application compatibility

[Windows compatibility foundation](WINDOWS_COMPATIBILITY.md) documents PE inspection, isolated prefix profiles, CLI diagnostics and implementation status against the 66-point specification. [DuckBridge](DUCKBRIDGE.md) adds local runtime inventory and structured dry-run plans for compatible backends; neither layer starts a target process.

## Capability completeness standard

[Engineering Evolution and Capability Completeness Standard](ENGINEERING_EVOLUTION_FRAMEWORK.md) — canonical vocabulary, maturity states, measurable acceptance gates, architecture and extension rules, compatibility and release criteria.

## Native boot image

[Bootable stage-0 image](BOOTABLE_IMAGE.md) documents the pinned Limine BIOS/UEFI boot path, freestanding x86_64 ELF, reproducible ISO assembly, QEMU boot checks, third-party notices and current kernel limitations.

## Native implementation planning

- [Native implementation roadmap](IMPLEMENTATION_ROADMAP.md) — staged gates from the host-tested boot handoff through firmware bring-up, memory, scheduling, process isolation, IPC, drivers, storage, native desktop and image qualification.
- [Implementation status](IMPLEMENTATION_STATUS.md) — current delivered/partial boundaries with source and test evidence.
- [Cross-repository implementation-gap audit](IMPLEMENTATION_GAP_AUDIT_2026-11-25.md) — first-pass inventory of all five repositories, open PR queue, confirmed implementation gaps and evidence requirements; remaining full PR/Markdown review is tracked in the document.

## Human continuity research infrastructure

- [HC-CRG Federation and Workbench v1](HC_CRG_FEDERATION_AND_WORKBENCH_V1.md) — six-repository ownership map, evidence maturity, human-governance invariants and specification-only local workbench boundary.
