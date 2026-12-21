# DAK documentation

> **Psychoporter 666 documentation profile v1.0** · Reviewed 2026-12-02 (UTC)

Start with the [project README](../README.md) for the current Stage 1 boot evidence, native DAK host application and release boundary. Read [the repository layout](REPOSITORY_LAYOUT_AND_GOVERNANCE_V1.md), [GitHub governance requirements](GITHUB_GOVERNANCE.md), [pinned dependencies](../DEPENDENCIES.md) and [security policy](../SECURITY.md) before changing repository infrastructure. The [documentation map](INFORMATION_ARCHITECTURE.md) links the full catalogue.

- [Architectural restructuring program v1](ARCHITECTURAL_RESTRUCTURING_PROGRAM_V1.md) — repository-specific module boundaries, dependency direction, migration gates and acceptance criteria.

- [Source decomposition v1](SOURCE_DECOMPOSITION_V1.md) — implemented native CMake module boundaries, compatibility aggregates and remaining Reaper/Pytyliki migration gates.

## Current maturity boundary

The verified kernel milestone is the x86_64 Stage 1 boot path and its host/QEMU checks. The Qt desktop is a host application; Reaper policy descriptors are reference contracts; the browser preview is illustrative. None of these is evidence of a kernel-owned user session or privileged subsystem. For current delivered, partial and pending work, use [Implementation status](IMPLEMENTATION_STATUS.md) and the project [README](../README.md).

## Architecture and restructuring

- [Architectural restructuring v1](ARCHITECTURAL_RESTRUCTURING_V1.md) — module ownership, allowed dependency direction, staged extraction and parity gates.

## NEXUS system architecture

[NEXUS System Components and Internal Services v1](NEXUS_SYSTEM_SERVICES_V1.md) defines component ownership, the six internal service descriptors, cross-repository boundaries and implementation gates. Its machine-readable registry is `../catalogs/nexus-system-services.v1.json` and its schema is `../schemas/nexus-system-services.v1.schema.json`.

## Gaming and frame-time architecture

- [DAK Gaming System Architecture v1](DAK_GAMING_SYSTEM_ARCHITECTURE_V1.md) — Reaper session policy, task-class precedence, frame-time budgets, quiet mode, consent/rollback gates and native implementation boundaries.
- [Gaming Performance Policy — 66 rules](GAMING_POLICY_66.md) — canonical detection, CPU, memory, graphics, I/O and power/reliability catalogue.

## Desktop and application interfaces

- [DAK System Surface 130 v1](DAK_SYSTEM_SURFACE_130_V1.md) — canonical 130-item OS surface catalogue, Reaper admission policy and the first bounded native kernel desktop-state slice.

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

## Project identity and quality policy

- [Project quality policy v1](../DAK/system/project_quality.rpr) — Reaper-native synonym catalogue and policy checks for specialization, respectful interaction, formula error budgets, canonical naming, evidence-backed claims and measured recognition. This remains a reference-policy layer; the current Stage 1 kernel does not enforce it.

## Native boot and kernel

- [Bootable Stage 1 image](BOOTABLE_IMAGE.md) — pinned Limine BIOS/UEFI path, image assembly and QEMU checks.
- [Implementation status](IMPLEMENTATION_STATUS.md) — delivered, partial and pending subsystems.
- [Core subsystem MVP](CORE_MVP_V1.md) — Reaper reference contracts and native-enforcement boundary.
- [x86_64 exception handling](X86_64_EXCEPTION_HANDLING.md) — current exception/interrupt progress and remaining work.
- [GENREFLOW MIDI admission contract v1](GENREFLOW_MIDI_ADMISSION_V1.md) — bounded offline import policy; no realtime playback, upload or kernel enforcement.

## Ecosystem and security

- [Ecosystem integration](ECOSYSTEM_INTEGRATION.md) — peer repositories, source pins and adapters.
- [Reaper neural-service admission policy v1](REAPER_NEURAL_SERVICE_POLICY_V1.md) — bounded user-space workload admission, explicit effects and the kernel-enforcement boundary.
- [Repository federation](REPOSITORY_FEDERATION.md) — repository-level integration record.
- [Ecosystem branch consolidation](ECOSYSTEM_BRANCH_CONSOLIDATION_V1.md) — five-repository inventory, PR dependency order, main rulesets and controlled merge procedure.
- [BAV security bundle](BAV_SECURITY_BUNDLE_V1.md) — declarative format and planned security services; schema validation is not scanning or signature verification.
- [Windows compatibility](WINDOWS_COMPATIBILITY.md) and [DAKBridge](DAKBRIDGE.md) — offline inspection and dry-run plans, not target-process execution.

## Education and learning

- [Early mathematics through play](EARLY_MATH_FOR_PRESCHOOLERS.md) — parent/educator guide and the versioned local activity pack.

- [DAK Reaper + Pytyliki source inventory](REAPER_PYTYLIKI_SOURCE_INVENTORY.md) — OS/application ownership, executable-source baseline and native migration gates.

## Planning and evidence

- [Reaper + Pytyliki-only migration program](REAPER_PYTYLIKI_ONLY_MIGRATION_PROGRAM.md) — 50 dependency-ordered PR slices, source-language boundaries and auto-merge gates.
- [Project evolution ladder](PROJECT_EVOLUTION_LADDER.md) — cumulative evidence gates.
- [Implementation roadmap](IMPLEMENTATION_ROADMAP.md) — staged native implementation.
- [Unified documentation standard](UNIFIED_DOCUMENTATION_STANDARD.md) — terminology, maturity states and evidence rules.
- [Engineering evolution framework](ENGINEERING_EVOLUTION_FRAMEWORK.md) — completeness and acceptance criteria.

Describe behavior from source, build configuration, schemas, tests and CI. Mark future work as planned; never present a host prototype or a policy contract as native kernel enforcement.

## Repository structure

- [Repository structure standard](REPOSITORY_STRUCTURE_STANDARD.md) — shared logical architecture and adoption requirements for the Ivan-VHS repositories.
- [DAK repository profile](REPOSITORY_STRUCTURE_PROFILE.md) — actual canonical source paths and subsystem boundaries.
- [Repository layout and governance v1](REPOSITORY_LAYOUT_AND_GOVERNANCE_V1.md) — physical tree, source ownership, runtime boundaries and planned subsystem gates.
- [GitHub governance](GITHUB_GOVERNANCE.md) — desired main-branch rules and remote settings that still require verification. — maps the standard to the Reaper-native OS, kernel, desktop and test layout.
