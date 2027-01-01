# DAK documentation

- [Unified Desktop and Mobile Platform v1](UNIFIED_DESKTOP_MOBILE_PLATFORM_V1.md) — one DAK product across x86-64 PCs and ARM64 phones, shared C11 core, platform boundaries and release gates.
- [Universal Phone Compatibility v1](UNIFIED_PHONE_COMPATIBILITY_V1.md) — multi-vendor phone coverage tiers, Android GSI/GKI eligibility, iPhone companion limits and per-model release evidence.
- [Phone device profile registry](../mobile-os/device-profiles/README.md) — exact model/codename/SoC inventory and port verification rules.
- [ADR-0004 — One DAK product across desktop and phone](adr/0004-unified-desktop-mobile-platform.md) — accepted source-ownership and platform-profile decision.

- [Duck DABI64 Ring 3 bootstrap v1](DUCK_DABI64_RING3_BOOTSTRAP_V1.md) — active Limine process path, DPL3 syscall gate, bounded ELF loader and first `duck-init` smoke process.
- [Duck userland vertical slice v1](DUCK_USERLAND_VERTICAL_SLICE_V1.md) — exact Boot → Kernel → DABI64 → Ring 3 → Mora → system-app gates and current host/native maturity boundaries.
- [Duck GPU system service v2](DUCK_GPU_SERVICE_V2.md) — capability-gated provider broker, process-owned resource/fence handles and native system-service maturity.


## Documentation governance

- [Unified documentation and semantics standard](UNIFIED_DOCUMENTATION_STANDARD.md) — shared terminology, status, evidence and consolidation rules.
- [Documentation application matrix](DOCUMENTATION_APPLICATION_MATRIX_V1.md) — repository-specific source-of-truth boundaries for all ten projects.
- [Documentation control](DOCUMENTATION_CONTROL.md) — DAK-specific publication and review gates.

- [Virtualization Lab v1](VIRTUALIZATION_LAB_V1.md) — QEMU PC/ARM64 system guests, Android AVD startup, test-mode storage and host prerequisites.

## Executable implementation

- [Duck initial user stack builder v1](DUCK_USER_STACK_BOOTSTRAP_V1.md) — bounded x86-64 argc/argv/envp layout builder; it does not launch a Ring 3 process.


- [DAK Universal Bundle Loader v1](DAK_UNIVERSAL_BUNDLE_LOADER_V1.md) — signed-release-manifest contract, bounded HTTPS downloads, DAK/ANTHEM delivery matrix and fail-closed handoff to the existing installer.



- [Duck Polyglot Systems v1](DUCK_POLYGLOT_SYSTEMS_V1.md) — bounded HTML, SQL, JSON and Malbolge intake, Reaper policy, VHS-IR v2 integration boundary and native maturity.

- [Cross-repository implementation status matrix](IMPLEMENTATION_STATUS_MATRIX_V1.md) — implemented code, partial subsystems and remaining production gates across all six repositories.
- [DuckOS Reaper System Manager v1](SYSTEM_MANAGER_V1.md) — generation-aware process control, DABI64 request composition, signed ELF launch admission, kernel/CPU gates and service supervision.
- [Duck desktop suite — Reaper control plane v1](REAPER_DESKTOP_SUITE_V1.md) — antivirus, file manager, boot/OS selection, Ventu plugin policy, IDE profiles, 24 widgets, Jora, packages, launcher, Potreby, calendar and repository modes.

- [DAK Game Engine — Next-Level Subsystem Map v1](DAK_GAME_ENGINE_NEXT_LEVEL_V1.md)
- [DAK Game Runtime Services v1](DAK_GAME_RUNTIME_SERVICES_V1.md) — bounded C17 ECS, 2D scene and skeletal animation, input/network/replay, asset lifecycle, render graph and UI-neutral editor model. — ownership, implementation maturity and acceptance gates for ECS, scene graph, physics, rendering, assets, animation, audio, input, networking, replay, scripting and editor.

- [DAK Game Engine — Next-Level Subsystem Map v1](DAK_GAME_ENGINE_NEXT_LEVEL_V1.md)
- [DAK Game Runtime Services v1](DAK_GAME_RUNTIME_SERVICES_V1.md) — bounded C17 ECS, 2D scene and skeletal animation, input/network/replay, asset lifecycle, render graph and UI-neutral editor model. — ownership, implementation maturity and acceptance gates for ECS, scene graph, physics, rendering, assets, animation, audio, input, networking, replay, scripting and editor.

- [Executable LCO + Digital Necropolis backend v1](EXECUTABLE_LCO_DN_BACKEND_V1.md) — including authenticated cross-repository evidence receipts. — SQLite archive, provenance/fixity, loopback API, observation ledger and scoped SASV evaluation.



## 🧸 Kids’ Corner

**What is this?** This page is a map of DAK technical documents. It points to system parts, services, boot evidence and project rules.

**How do I use it?** Choose one topic and open its page. Read the status and safety limits before following any build or boot instructions.

**Remember:** A design or roadmap describes a plan; it does not prove that the feature is already working on a real computer.

**Little dictionary:** architecture = the system’s plan; boot = the computer starting; evidence = a record of what was actually tested.


> **Psychoporter 666 documentation profile v1.0** · Reviewed 2026-11-25 (UTC)

Start with the [project README](../README.md) for the current Stage 1 boot evidence, native DAK host application and release boundary. Read [the repository layout](REPOSITORY_LAYOUT_AND_GOVERNANCE_V1.md), [GitHub governance requirements](GITHUB_GOVERNANCE.md), [pinned dependencies](../DEPENDENCIES.md) and [security policy](../SECURITY.md) before changing repository infrastructure. The [documentation map](INFORMATION_ARCHITECTURE.md) links the full catalogue.

- [DAK brand positioning](BRAND_POSITIONING_V1.md) — product naming, public category and kernel/host communication boundaries.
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

## Engineering system

- [Duck Polyglot Platform Profile v1](DUCK_POLYGLOT_PLATFORM_PROFILE_V1.md) — component language ownership, privilege domains and fail-closed support evidence.

- [Engineering governance v1](ENGINEERING_GOVERNANCE_V1.md) — documentation SSOT, build ownership, file hygiene and release evidence.
- [DAK Component Fabric v1](DAK_COMPONENT_FABRIC_V1.md) — unified catalogue for frameworks, subsystems, services, applications and external integrations, with dependency validation and composition planning.
- [Mora System Atlas v1](DAK_SYSTEM_ATLAS_V1.md) — read-only, navigable system map of component layers, dependencies, maturity and integration order.
- [Duck Native Desktop Core v1](DUCK_NATIVE_DESKTOP_CORE_V1.md) — executable C11 rendering, compositor, window, display, theme, animation, notification, accessibility, settings, app-launcher, system-monitor, focused input, touchscreen gestures, UTF-8 font layout and app-event services with explicit host/device limits.
- [Duck Bounded VFS v1](DUCK_BOUNDED_VFS_V1.md) — executable memory-backed filesystem core, file handles, permissions, rename/unlink and traversal checks; persistent block storage remains gated.
- [Duck PCI Inventory v1](DUCK_PCI_INVENTORY_V1.md) — bounded bridge-aware PCI/PCIe identity and capability enumeration; BAR mapping, DMA and device drivers remain separate qualification gates.
- [Duck ACPI MADT Parser v1](DUCK_ACPI_MADT_V1.md) — checksum-verified Local APIC/x2APIC, IOAPIC, interrupt override and NMI topology parser; hardware initialization remains separate.
- [Duck Static ELF64 Loader v1](DUCK_ELF64_LOADER_V1.md) — bounded ET_EXEC x86_64 segment validation, W^X policy and transactional address-space callbacks; Ring 3 remains separate.
- [Duck Bounded IPC Broker v1](DUCK_BOUNDED_IPC_V1.md) — fixed-capacity service endpoints, generation handles, sender ACLs and owner-only FIFO receive.
- [Architecture Decision Records](adr/README.md) — accepted architectural decisions.
- [Mathematical invariant index](../math/README.md) — traceability for selected algorithms and kernel invariants.
- [Architectural restructuring program](ARCHITECTURAL_RESTRUCTURING_PROGRAM_V1.md) — component boundaries and staged migration plan.

## Engineering system

- [Engineering governance](ENGINEERING_GOVERNANCE_V1.md) — SSOT, file hygiene and verification.
- [Architecture Decision Records](adr/README.md) — accepted ownership decisions.
- [Mathematical invariant index](../math/README.md) — selective algorithm-to-code references.
- [Architectural restructuring](ARCHITECTURAL_RESTRUCTURING_PROGRAM_V1.md) — module boundaries and migration gates.

## Current maturity boundary

[DAK Full System implementation plan](FULL_SYSTEM_IMPLEMENTATION_PLAN.md) defines the ten native OS domains, their dependency order, evidence maturity and ISO release gates. The machine-readable register is [full-system-roadmap.v1.json](../.architecture/full-system-roadmap.v1.json); it is checked by the dedicated CI validator.

## Repository OS and distribution lifecycle

- [Architectural restructuring v1](ARCHITECTURAL_RESTRUCTURING_V1.md) — module ownership, allowed dependency direction, staged extraction and parity gates.

## System services

- [Runtime Capability Completion v1](RUNTIME_CAPABILITY_COMPLETION_V1.md) — on-demand user-space completion of missing actions, capability checks, isolated verification, generation-based activation and rollback.
- [DAK Service Recovery Policy v1](DAK_SERVICE_RECOVERY_POLICY_V1.md) — bounded restart attempts, exponential backoff, rolling failure windows and explicit quarantine; native supervisor integration remains pending.

- [AETHER-PULSE v1 — opt-in desktop/mobile performance coordination](AETHER_PULSE_ARCHITECTURE_V1.md) — explicit consent, local aggregate metrics, bounded profile recommendations and RMSP-based bilateral sync; architecture/policy only, no release binaries.
- [DAK Mesh Sync Service — RMSP v1](DAK_MESH_SYNC_PROTOCOL_V1.md) — authenticated QUIC-based Desktop/Mobile session replication, causal metadata, durable delta delivery, Global Hive peer admission reuse, conflict policy and mobile offline behavior; specified-only.

[NEXUS System Components and Internal Services v1](NEXUS_SYSTEM_SERVICES_V1.md) is retained as a historical design artifact under its original filename. Its name is not DAK product identity or a new runtime namespace. New product contracts use DAK naming. Its machine-readable registry is **../catalogs/nexus-system-services.v1.json** and its schema is **../schemas/nexus-system-services.v1.schema.json**.

## Gaming and frame-time architecture

- [DAK Game Engine Core v1](DAK_GAME_ENGINE_CORE_V1.md) — executable C17 bounded 2D world/ECS substrate, fixed-step simulation, event/input queues, render/audio intent and Reaper command contract; partial user-space implementation, not the complete Game Runtime.

- [DAK Game Sprite Import v1](DAK_GAME_SPRITE_IMPORT_V1.md) — bounded BMP/TGA and optional PNG/WebP decoding, premultiplied RGBA8 import, generation-safe asset registration, texture-provider callbacks and render-catalog publication; GPU upload is still host-provider work.
- [DAK → HopeYouRise Render Snapshot Bridge v1](DAK_HOPE_YOU_RISE_BRIDGE_V1.md) — generation-safe, deterministic Q16.16 SoA projection from the authoritative DAK world into Reaper/HopeYouRise render data; C17 bridge only, no GPU effects.
- [DAK Gaming System Architecture v1](DAK_GAMING_SYSTEM_ARCHITECTURE_V1.md) — Reaper session policy, task-class precedence, frame-time budgets, quiet mode, consent/rollback gates and native implementation boundaries.
- [DAK Game-First Backend Architecture v1](DAK_GAME_FIRST_BACKEND_V1.md) — Hyper-Game P/E scheduling policy, frame/VRAM admission, SignalVault, VWE attestation, versioned contracts and native enforcement gates.
- [Gaming Performance Policy — 66 rules](GAMING_POLICY_66.md) — canonical detection, CPU, memory, graphics, I/O and power/reliability catalogue.

## Federated source projects

[Repository federation](REPOSITORY_FEDERATION.md) documents the four pinned project checkouts, their commit and licence registry, synchronization tool and service boundaries. The machine-readable source registry is [repositories.v1.json](../federation/repositories.v1.json).
- [Reaper OS source ownership audit v1](REAPER_OS_SOURCE_OWNERSHIP_AUDIT_V1.md) — initial inventory of historical DAK-specific OS artifacts in Reaper and the staged migration boundary.

## Desktop and application interfaces

- [MORA native visual core v1](MORA_NATIVE_VISUAL_CORE_V1.md) — shared freestanding C11 palette/material profile, kernel boot appearance, Qt shell and EGL/GLES integrations, plus kernel-desktop maturity gates.

- [DAK Virtual Machine Center v1](DAK_VIRTUAL_MACHINE_CENTER_V1.md) — full-system QEMU desktop guests, Android Emulator AVDs, qcow2 snapshot overlays and host-side security boundaries.
- [Kavun Visual Web Search v1](KAVUN_VISUAL_WEB_SEARCH_V1.md) — consent-based reverse visual search, floating result-card behavior, Google Web Detection adapter contract and C11 core status.
- [MORA unified shell specification](DAK_MORA_SHELL_CONSOLIDATED_V1.md) — consolidated desktop composition, warm visual system, catalogue, 55 UX requirements, implementation boundaries and release gates.
- [DAK Desktop](DAK_DESKTOP.md) — native host shell, DAK-owned Reaper-language session policies and interactive HTML demo.
- [DAK Cross-Platform Shell Policy v1](DAK_CROSS_PLATFORM_SHELL_POLICY_V1.md) — DAK-owned desktop/mobile shell contracts, shared MORA adaptation, bounded input/surface/portal rules and reference-runtime verification.
- [DAK native integration](MORA_INTEGRATION.md) — host-native Qt 6 application, top-level windows and native-service boundary.
- [DAK Commons](MORA_COMMONS.md) — local app-discovery hub and catalogue responsibilities.
- [Mora Amber reference](MORA_AMBER_DESIGN_SYSTEM.md) — earlier warm material language; the consolidated MORA specification defines the current visual target.
- [Browser reference preview](../desktop/index.html) — retained browser prototype, not a native compositor.

## Learning and family experience

- [Early mathematics encyclopedia (RU)](EARLY_MATHEMATICS_ENCYCLOPEDIA_RU.md) — family-facing guide from infancy to school entry, including counting, geometry, measurement, patterns, games and safety.
- [Early mathematics experience v1](EARLY_MATHEMATICS_EXPERIENCE_V1.md) — age-flexible product principles, safety rules, activity content contract and cross-repository responsibilities. This is a specification, not a shipped app.

## Native boot and kernel
- [GENREFLOW MIDI admission contract v1](GENREFLOW_MIDI_ADMISSION_V1.md) — bounded offline import policy; no realtime playback, upload or kernel enforcement.

- [Native kernel integrity contracts v1](NATIVE_KERNEL_CORE_V1.md) — immutable verification snapshots, predictive revalidation, exact install completion and unified application byte/memory/sector validation; privileged enforcement remains pending.

- [DAK Helix Kernel Foundation v1](DAK_HELIX_KERNEL_V1.md) — hybrid kernel model, x86_64 boot path, buddy allocator, scheduler/context integration and maturity gates.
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
- [Reaper Backend Binding v1](REAPER_BACKEND_BINDING_V1.md) — DAK IPC, service-supervisor, VFS/storage ownership and privileged native-adapter boundary.
- [Repository federation](REPOSITORY_FEDERATION.md) — repository-level integration record.
- [Ecosystem branch consolidation](ECOSYSTEM_BRANCH_CONSOLIDATION_V1.md) — five-repository inventory, PR dependency order, main rulesets and controlled merge procedure.
- [BAV security bundle](BAV_SECURITY_BUNDLE_V1.md) — declarative format and planned security services; schema validation is not scanning or signature verification.
- [Windows compatibility](WINDOWS_COMPATIBILITY.md) and [DAKBridge](DAKBRIDGE.md) — offline inspection and dry-run plans, not target-process execution.

[DAK Extended Terminal](EXTENDED_TERMINAL.md) documents the separate allowlisted user-space command environment, command registry, local configuration, bounded history, extension contract and security boundaries.

## Native workbench

[Native Reaper integration](REAPER_INTEGRATION.md) documents the pinned Reaper toolchain, DAK CLI and native desktop workbench, bounded execution/AOT operations, and stdio LSP/DAP hand-off.

The Reaper-side DAK system-service contracts are documented in [DAK_SYSTEM_SERVICES.md](https://github.com/Ivan-VHS/Reaper/blob/main/docs/DAK_SYSTEM_SERVICES.md) and registered in [dak_system_services.v1.json](https://github.com/Ivan-VHS/Reaper/blob/main/language/dak_system_services.v1.json). They define versioned service boundaries and acceptance criteria; they do not issue syscalls or replace kernel/HAL providers.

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

[Windows compatibility foundation](WINDOWS_COMPATIBILITY.md) documents PE inspection, isolated prefix profiles, CLI diagnostics and implementation status against the 66-point specification. [DAKBridge](DAKBRIDGE.md) adds local runtime inventory and structured dry-run plans for compatible backends; neither layer starts a target process.

## Capability completeness standard

[Engineering Evolution and Capability Completeness Standard](ENGINEERING_EVOLUTION_FRAMEWORK.md) — canonical vocabulary, maturity states, measurable acceptance gates, architecture and extension rules, compatibility and release criteria.

## Native boot image

[Bootable stage-0 image](BOOTABLE_IMAGE.md) documents the pinned Limine BIOS/UEFI boot path, freestanding x86_64 ELF, reproducible ISO assembly, QEMU boot checks, third-party notices and current kernel limitations.

## Native implementation planning

- [Native implementation roadmap](IMPLEMENTATION_ROADMAP.md) — staged gates from the host-tested boot handoff through firmware bring-up, memory, scheduling, process isolation, IPC, drivers, storage, native desktop and image qualification.
- [Implementation status](IMPLEMENTATION_STATUS.md) — current delivered/partial boundaries with source and test evidence.
- [Cross-repository implementation-gap audit](IMPLEMENTATION_GAP_AUDIT_2026-11-25.md) — first-pass inventory of all five repositories, open PR queue, confirmed implementation gaps and evidence requirements; remaining full PR/Markdown review is tracked in the document.

## Repository structure

- [Repository structure profile](REPOSITORY_STRUCTURE_PROFILE.md) — canonical directory map, ownership boundaries and safe migration rules.
- [Unified repository structure standard](REPOSITORY_STRUCTURE_STANDARD.md) — shared rules for files, branches, history and CI.

## Repository reorganization

- [Repository-specific reorganization plan](REPOSITORY_REORGANIZATION_PLAN.md) — concrete migration priorities, canonical paths, safety boundaries and acceptance checks.

## Reaper system utilities

- [Duck: three Reaper system programs](SYSTEM_PROGRAMS_3.md) — initramfs verification, physical-frame accounting and firewall-rule validation, with bounded native snapshots and capability admission.

## Compatibility and desktop personalization

- [Duck application compatibility and Mora personalization v1](COMPATIBILITY_AND_PERSONALIZATION_V1.md) — Reaper admission for PE/ELF and compatibility adapters, safe installer policy, theme/typography/wallpaper profiles and native integration maturity.


## Documentation quality profile

- [Repository documentation profile](DOCUMENTATION_PROFILE_V1.md) — this project's minimum context, technical details, evidence and useful-visual rules for independently readable pages.
- [Shared documentation standard v1.3](https://github.com/Ivan-VHS/DAK/blob/docs/standalone-visual-documentation-v1/docs/UNIFIED_DOCUMENTATION_STANDARD.md) — common document roles, self-containment, technical preservation and visual-information acceptance.
