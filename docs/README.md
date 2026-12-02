# DuckOS documentation

## Desktop and application interfaces

[Mora native desktop](../duckos/mora/native_ui.py) is the current user-space launcher and system-control surface. Its neutral application discovery hub, **Mora Commons**, is documented in [Mora Commons](MORA_COMMONS.md). Its application and native-service boundaries are described in [Mora shell and native integration](MORA_INTEGRATION.md). The [Mora Boost and OPlague gaming integration](GAMING_PERFORMANCE_INTEGRATION.md) describes measured telemetry, reversible Windows sessions and the future native bridge contract.

[Unify manual transfer format v1](UNIFY_TRANSFER_FORMAT_V1.md) specifies the bounded JSON file used for manual tab, clip and selected-setting transfer in the earlier browser prototype. Its schema is [unify.transfer.v1.schema.json](../schemas/unify.transfer.v1.schema.json).

## Project catalogue and ownership

[1,000-program catalogue integration](PROGRAM_CATALOGUE_INTEGRATION.md) assigns ownership and integration boundaries across Pytyliki, Reaper, OPlague, VentuSample and DuckOS. Its machine-readable source is [ivan-vhs-program-adoption.v1.json](../manifests/ivan-vhs-program-adoption.v1.json), validated against [its schema](../schemas/ivan-vhs-program-adoption.v1.schema.json).

The ownership catalogue is an architecture/adoption contract. It does not assert that 1,000 upstream packages are copied, installed or implemented.

[The current Mora shell](../mora/index.html) — unified home screen, seven original and thirteen extended app identities, plus ten system tools including Foundry and Mora Commons.

The previous HTML prototypes have been removed. Mora remains a user-space application and is not the DuckOS compositor or proof that kernel and hardware services are available.

## Command-line tools

[DuckOS Extended Terminal](EXTENDED_TERMINAL.md) documents the separate allowlisted user-space command environment, command registry, local configuration, bounded history, extension contract and security boundaries.

## Native workbench

[Native Reaper integration](REAPER_INTEGRATION.md) documents the process-isolated Reaper Studio launcher, static-check bridge and Duck Desktop panel. [Native specialist applications](NATIVE_PROJECT_APPLICATIONS.md) documents the Mora launcher for Reaper, Pytyliki, OPlague and VentuSample.

## Desktop optimization

[Duck Desktop optimization](DESKTOP_OPTIMIZATION.md) documents the native user-space maintenance window, read-only audit, safe file organization, reversible per-user startup controls and the current compositor boundary.

## Native settings and user-space tools

[Deep settings and user-space tools](DEEP_SETTINGS_AND_USERLAND_TOOLS.md) documents the user-scoped settings store, profile transactions, native Duck Desktop settings panel, bounded history and the implemented safe utility commands. It also lists functions that still require privileged services or hardware providers.

## Product specification

## DuckOS system contracts

## Katyuhen ecosystem

[Katyuhen](KATYUHEN_ECOSYSTEM.md) is the shared directory and federation contract for DuckOS/Mora, Reaper, OPlague, Pytyliki and VentuSample. The canonical project graph is [ecosystem/katyuhen.v1.json](../ecosystem/katyuhen.v1.json); Mora exposes it through the Katyuhen system panel.

## Personal application suite

[Mora Personal Suite](PERSONAL_SUITE.md) describes fifteen local-first apps, their shared profile, privacy boundaries, cross-app actions and current browser-shell maturity. The machine-readable inventory is [personal-suite.v1.json](../catalogs/personal-suite.v1.json), with [JSON Schema](../schemas/personal-suite.v1.schema.json).

## Mora language and chronology

[Mora language, chronology and recovery contracts](MORA_LANGUAGE_AND_CHRONOLOGY.md) documents the Russian/Ukrainian interface layer, command semantics, BigInt deep-time model, CRC32-checked preference history and the boundary between shell update planning and native A/B boot updates.

## Roadmap and coordinated engineering plans

[Repository-wide Markdown and Roadmap Execution Plan](MARKDOWN_AND_ROADMAP_EXECUTION_PLAN.md) governs the complete 32-file Markdown inventory, technical plans, document ownership, implementation evidence, dependency-aware parallel work, verification gates and coordinated documentation updates.

[Repository-wide implementation directives](REPOSITORY_EVOLUTION_DIRECTIVES.md) retains the canonical 20 directions and their engineering outcomes. [Engineering Evolution Framework](ENGINEERING_EVOLUTION_FRAMEWORK.md) defines the shared adoption model. [Implementation status](IMPLEMENTATION_STATUS.md) remains the dated evidence-based snapshot; it is not a roadmap and must not be used to infer unimplemented work as delivered.

## Normative standard

## Normative standards and validation

## Documentation rules

Describe current behavior from the source, build configuration and tests. Mark designs and future work as specified or planned; do not present them as implemented. Keep kernel, boot, driver, runtime, graphics and desktop claims tied to concrete source paths and reproducible verification evidence.

This index is a documentation entry point. It does not itself assert that any particular subsystem is implemented or absent.

## Windows application compatibility

[Windows compatibility foundation](WINDOWS_COMPATIBILITY.md) documents PE inspection, isolated prefix profiles, CLI diagnostics and implementation status against the 66-point specification. [DuckBridge](DUCKBRIDGE.md) adds local runtime inventory and structured dry-run plans for compatible backends; neither layer starts a target process.

## Current ecosystem engineering baseline

[ECOSYSTEM_ENGINEERING_STANDARD.md](ECOSYSTEM_ENGINEERING_STANDARD.md) defines the current five-repository ownership map, stack-specific build/test commands, shared quality requirements, audit sequence and release gates. It complements this repository's own architecture and engineering contracts; source, tests and CI remain the evidence for implementation status.
