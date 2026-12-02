# DAK documentation

- [DAK Language and Execution Architecture v1](DAK_LANGUAGE_AND_EXECUTION_ARCHITECTURE_V1.md) — canonical language ownership, versioned bridges, privilege validation, subsystem responsibilities and evidence gates.

> **Psychoporter 666 documentation profile v1.0** · Reviewed 2026-12-02 (UTC)

Start with the [project README](../README.md) for the current Stage 1 boot evidence, native DAK host application and release boundary. Read [the repository layout](REPOSITORY_LAYOUT_AND_GOVERNANCE_V1.md), [GitHub governance requirements](GITHUB_GOVERNANCE.md), [pinned dependencies](../DEPENDENCIES.md) and [security policy](../SECURITY.md) before changing repository infrastructure. The [documentation map](INFORMATION_ARCHITECTURE.md) links the full catalogue.

- [Architectural restructuring program v1](ARCHITECTURAL_RESTRUCTURING_PROGRAM_V1.md) — repository-specific module boundaries, dependency direction, migration gates and acceptance criteria.

- [Source decomposition v1](SOURCE_DECOMPOSITION_V1.md) — implemented native CMake module boundaries, compatibility aggregates and remaining Reaper/Pytyliki migration gates.

## Current maturity boundary

The verified kernel milestone is the x86_64 Stage 1 boot path and its host/QEMU checks. The Qt desktop is a host application; Reaper policy descriptors are reference contracts; the browser preview is illustrative. None of these is evidence of a kernel-owned user session or privileged subsystem. For current delivered, partial and pending work, use [Implementation status](IMPLEMENTATION_STATUS.md) and the project [README](../README.md).

## Architecture and restructuring

- [DAK software taxonomy v1](DAK_SOFTWARE_TAXONOMY_V1.md) — all 32 software categories mapped to five layers, with ownership, execution domain, evidence, maturity and implementation gates.

- [Architectural restructuring v1](ARCHITECTURAL_RESTRUCTURING_V1.md) — module ownership, allowed dependency direction, staged extraction and parity gates.

## NEXUS system architecture

[NEXUS System Components and Internal Services v1](NEXUS_SYSTEM_SERVICES_V1.md) defines component ownership, the six internal service descriptors, cross-repository boundaries and implementation gates. Its machine-readable registry is `../catalogs/nexus-system-services.v1.json` and its schema is `../schemas/nexus-system-services.v1.schema.json`.

## Gaming and frame-time architecture

- [DAK Gaming System Architecture v1](DAK_GAMING_SYSTEM_ARCHITECTURE_V1.md) — Reaper session policy, task-class precedence, frame-time budgets, quiet mode, consent/rollback gates and native implementation boundaries.
- [DAK Game-loop Scheduler v1](DAK_GAME_LOOP_SCHEDULER_V1.md) — `dak.sched` service policy, `dak.game-profile.v1`, normalized topology/telemetry contracts, frame-budget hysteresis and Pytyliki KAPI boundary.
- [Gaming Performance Policy — 66 rules](GAMING_POLICY_66.md) — canonical detection, CPU, memory, graphics, I/O and power/reliability catalogue.

## Desktop and application interfaces

- [DAK Desktop](DAK_DESKTOP.md) — native host shell, Reaper session policies and interactive HTML demo.
- [DAK native integration](MORA_INTEGRATION.md) — host-native Qt 6 application, top-level windows and native-service boundary.
- [DAK Commons](MORA_COMMONS.md) — local app-discovery hub and catalogue responsibilities.
- [DAK design system](../MORA_DESIGN_SYSTEM.md) — versioned interface tokens and visual language.
- [Browser reference preview](../mora/index.html) — retained browser prototype, not a native compositor.

## Learning and family experience

- [Early mathematics encyclopedia (RU)](EARLY_MATHEMATICS_ENCYCLOPEDIA_RU.md) — family-facing guide from infancy to school entry, including counting, geometry, measurement, patterns, games and safety.
- [Early mathematics experience v1](EARLY_MATHEMATICS_EXPERIENCE_V1.md) — age-flexible product principles, safety rules, activity content contract and cross-repository responsibilities. This is a specification, not a shipped app.

## Project identity and quality policy

- [Project quality policy v1](../duckos/system/project_quality.rpr) — Reaper-native synonym catalogue and policy checks for specialization, respectful interaction, formula error budgets, canonical naming, evidence-backed claims and measured recognition. This remains a reference-policy layer; the current Stage 1 kernel does not enforce it.

## Native boot and kernel

- [Bootable Stage 1 image](BOOTABLE_IMAGE.md) — pinned Limine BIOS/UEFI path, image assembly and QEMU checks.
- [Implementation status](IMPLEMENTATION_STATUS.md) — delivered, partial and pending subsystems.
- [Core subsystem MVP](CORE_MVP_V1.md) — Reaper reference contracts and native-enforcement boundary.
- [x86_64 exception handling](X86_64_EXCEPTION_HANDLING.md) — current exception/interrupt progress and remaining work.
- [GENREFLOW MIDI admission contract v1](GENREFLOW_MIDI_ADMISSION_V1.md) — bounded offline import policy; no realtime playback, upload or kernel enforcement.

## Ecosystem and security

- [IVHS Ecosystem Release Governance](IVHS_ECOSYSTEM_RELEASE_GOVERNANCE.md) — exact-SHA repository catalog, declared dependency graph, migration evidence, compatibility matrices and fail-closed ecosystem manifests.

- [Ecosystem integration](ECOSYSTEM_INTEGRATION.md) — peer repositories, source pins and adapters.
- [Kaskad K3 host tool](KASKAD_K3_HOST_TOOL.md) — bounded native CLI included in the DAK release, with exact source and license pins.
- [Reaper neural-service admission policy v1](REAPER_NEURAL_SERVICE_POLICY_V1.md) — bounded user-space workload admission, explicit effects and the kernel-enforcement boundary.
- [Repository federation](REPOSITORY_FEDERATION.md) — repository-level integration record.
- [Ecosystem branch consolidation](ECOSYSTEM_BRANCH_CONSOLIDATION_V1.md) — five-repository inventory, PR dependency order, main rulesets and controlled merge procedure.
- [BAV security bundle](BAV_SECURITY_BUNDLE_V1.md) — declarative format and planned security services; schema validation is not scanning or signature verification.
- [Windows compatibility](WINDOWS_COMPATIBILITY.md) and [DAKBridge](DUCKBRIDGE.md) — offline inspection and dry-run plans, not target-process execution.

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
