# DuckOS documentation

## Full system implementation

[Duck Full System implementation plan](FULL_SYSTEM_IMPLEMENTATION_PLAN.md) defines the ten native OS domains, their dependency order, evidence maturity and ISO release gates. The machine-readable register is [full-system-roadmap.v1.json](../.architecture/full-system-roadmap.v1.json); it is checked by the dedicated CI validator.

## Desktop and application interfaces

## Architecture and delivery
- [System architecture](ARCHITECTURE.md) · [Implementation status](IMPLEMENTATION_STATUS.md) · [Native implementation roadmap](IMPLEMENTATION_ROADMAP.md)
- [Repository evolution directives](REPOSITORY_EVOLUTION_DIRECTIVES.md) · [Project overview](clusters/project-overview.md)

[NEXUS Architecture Profile v1](NEXUS_ARCHITECTURE_V1.md) defines the additive cross-project vocabulary and federation boundaries. [NEXUS Application Catalog v1](NEXUS_APPLICATION_CATALOG_V1.md) proposes separate, non-replacing specialist applications with explicit maturity gates.

[Unify manual transfer format v1](UNIFY_TRANSFER_FORMAT_V1.md) specifies the bounded JSON file used for manual tab, clip and selected-setting transfer in the earlier browser prototype. Its schema is [unify.transfer.v1.schema.json](../schemas/unify.transfer.v1.schema.json).

## Security and compatibility
- [BAV Security Bundle v1](BAV_SECURITY_BUNDLE_V1.md) · [BAV schema](../schemas/bav-security-bundle.v1.schema.json)
- [Windows compatibility](WINDOWS_COMPATIBILITY.md) · [DuckBridge](DUCKBRIDGE.md) · [Repository federation](REPOSITORY_FEDERATION.md)

## Engineering standards
- [Unified documentation and semantics](UNIFIED_DOCUMENTATION_STANDARD.md) · [Interaction and ergonomics](ERGONOMICS_AND_INTERACTION_STANDARD.md)
- [Capability completeness and evolution](ENGINEERING_EVOLUTION_FRAMEWORK.md)

## Runnable prototypes

[The current Mora shell](../mora/index.html) — unified home screen, first-party app identities and system tools, including Mora Commons, with local intent, preference, recovery, file-inspection and Mora Boost/OPlague entry points.

[The earlier seven-app Mora prototype](../prototype/mora-home.html) — retained as a reference while the unified shell evolves. Neither browser prototype is a native compositor or proof that kernel and hardware services are available.

## Command-line tools

[DuckOS Extended Terminal](EXTENDED_TERMINAL.md) documents the separate allowlisted user-space command environment, command registry, local configuration, bounded history, extension contract and security boundaries.

## Native workbench

[Native Reaper integration](REAPER_INTEGRATION.md) documents the process-isolated Reaper Studio launcher, static-check bridge and Duck Desktop panel.

## Desktop optimization

[Duck Desktop optimization](DESKTOP_OPTIMIZATION.md) documents the native user-space maintenance window, read-only audit, safe file organization, reversible per-user startup controls and the current compositor boundary.

## Product specification

[Preinstalled application suite](PREINSTALLED_APPLICATIONS.md) defines the default DuckOS application roles, their initial capability scope, boundaries and proposed cross-app workflows. The versioned inventory is available as [JSON](../catalogs/preinstalled-applications.v1.json) and validated against its [JSON Schema](../schemas/preinstalled-applications.v1.schema.json).

## Normative standards

[Reaper 666 category integration](REAPER_666_CATEGORIES.md) maps the canonical Reaper function taxonomy to DuckOS subsystem owners and maturity boundaries.

[Unified documentation and semantics standard](UNIFIED_DOCUMENTATION_STANDARD.md) defines the shared Ivan-VHS terminology, capability maturity, runtime states, verification outcomes, evidence rules and documentation acceptance criteria. It applies to new and materially revised documentation in this repository.

[Project Evolution Ladder](PROJECT_EVOLUTION_LADDER.md) defines the ten cumulative, evidence-led project-level maturity rungs; each repository maintains its own assessment record.

[DuckOS interaction and ergonomics standard](ERGONOMICS_AND_INTERACTION_STANDARD.md) defines motor, visual, cognitive, keyboard, window, accessibility, error-recovery, latency, privacy and measurement requirements for Mora and native applications.

[Psychoporter Code Style](PSYCHOPORTER_CODE_STYLE.md) defines the shared reader-centred code style for naming, control flow, architecture, errors, tests, comments and refactoring. It is an engineering heuristic standard, not a psychological diagnosis or a substitute for language, ABI and safety contracts.

## Security architecture

[BAV Security Bundle v1](BAV_SECURITY_BUNDLE_V1.md) specifies the signed declarative .bav detection-policy format, trust boundaries, planned scanner/broker/quarantine services, anti-rollback requirements and verification gates. Its [JSON Schema](../schemas/bav-security-bundle.v1.schema.json) validates bundle structure only; it does not verify signatures or scan files.

## Ecosystem integration

[Cross-repository integration](ECOSYSTEM_INTEGRATION.md) and the [machine-readable graph](../federation/integration-graph.v1.json) record peer repositories, adapters and maturity.

## Documentation rules

Describe current behavior from the source, build configuration and tests. Mark designs and future work as specified or planned; do not present them as implemented. Keep kernel, boot, driver, runtime, graphics and desktop claims tied to concrete source paths and reproducible verification evidence.

This index is a documentation entry point. It does not itself assert that any particular subsystem is implemented or absent.

## Windows application compatibility

[Windows compatibility foundation](WINDOWS_COMPATIBILITY.md) documents PE inspection, isolated prefix profiles, CLI diagnostics and implementation status against the 66-point specification. [DuckBridge](DUCKBRIDGE.md) adds local runtime inventory and structured dry-run plans for compatible backends; neither layer starts a target process.

## Capability completeness standard

[Engineering Evolution and Capability Completeness Standard](ENGINEERING_EVOLUTION_FRAMEWORK.md) — canonical vocabulary, maturity states, measurable acceptance gates, architecture and extension rules, compatibility and release criteria.

## Native boot image

[Bootable stage-0 image](BOOTABLE_IMAGE.md) documents the pinned Limine BIOS/UEFI boot path, freestanding x86_64 ELF, reproducible ISO assembly, QEMU boot checks, third-party notices and current kernel limitations.

[x86_64 CPU exception handling](X86_64_EXCEPTION_HANDLING.md) documents the IDT gate contract, CPU exception stubs, fatal diagnostics, QEMU marker and the remaining GDT/TSS/IST and interrupt-controller work.

## Monorepo and peer contracts

[Repository federation](REPOSITORY_FEDERATION.md) documents the complete vendored source layout, provenance lock, Git subtree import procedure and monorepo build policy. [NEXUS ecosystem integration](ECOSYSTEM_NEXUS_INTEGRATION.md) records the versioned peer interfaces, permitted data flows, security boundaries and remaining native DuckOS integration gates.

## Native implementation planning

- [Reaper 666 category integration](REAPER_666_CATEGORIES.md) · [Native implementation roadmap](IMPLEMENTATION_ROADMAP.md) — staged gates from the host-tested boot handoff through firmware bring-up, memory, scheduling, process isolation, IPC, drivers, storage, native desktop and image qualification.
- [Implementation status](IMPLEMENTATION_STATUS.md) — current delivered/partial boundaries with source and test evidence.

## Desktop and boot profiles

[Desktop session and boot target profiles](PLATFORM_PROFILES.md) lists the 20 DE/WM compatibility profiles, 20 classified boot entries, the Reaper switching policy and optional Limine UEFI/BIOS chainload menu configuration.
