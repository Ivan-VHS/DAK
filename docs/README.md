# DuckOS documentation

This index is the entry point for the browser desktop shell, Reaper system contracts, source federation, release tooling and implementation-status evidence.

## Start here

- [Root README](../README.md) — product scope, quick start, visual diagrams and major implementation boundaries.
- [Architecture](ARCHITECTURE.md) — product layers, system contracts and native bring-up gates.
- [Implementation status](IMPLEMENTATION_STATUS.md) — implemented Reaper contracts and partial/external native boundaries.
- [Build contracts](BUILD_CONTRACTS.md) — system manifest, image layout and driver ABI descriptions.
- [Deployment tooling](DEPLOYMENT.md) — component bundles, checksums, optional signing and non-destructive deployment planning.
- [Documentation control](DOCUMENTATION_CONTROL.md) — evidence, maturity and publication requirements.
- [README visual standard](README_VISUAL_STANDARD.md) — theme-aware hero, diagrams, screenshot provenance and navigation.
- [Unified documentation standard](UNIFIED_DOCUMENTATION_STANDARD.md) — shared project terminology and evidence policy.

## Desktop and application interfaces

- [Mora unified desktop](../mora/index.html) — current browser-local desktop shell.
- [Mora Commons](MORA_COMMONS.md) — application discovery hub.
- [Mora integration](MORA_INTEGRATION.md) — browser shell, native services and capability boundaries.
- [Mora gaming integration](GAMING_PERFORMANCE_INTEGRATION.md) — measured telemetry and reversible Windows session contracts.
- [Mora Design System](../MORA_DESIGN_SYSTEM.md) — canonical visual and interaction tokens.

## Source federation and native workbench

- [Repository federation](REPOSITORY_FEDERATION.md) — commit-pinned specialist projects and synchronization behavior.
- [Native Reaper integration](REAPER_INTEGRATION.md) — process-isolated Studio launcher and source-check bridge.
- [Extended Terminal](EXTENDED_TERMINAL.md) — allowlisted user-space command environment.

## Compatibility, hardware and applications

- [Windows compatibility](WINDOWS_COMPATIBILITY.md) — PE inspection, prefix profiles and CLI diagnostics.
- [DuckBridge](DUCKBRIDGE.md) — local runtime inventory and structured dry-run plans.
- [Preinstalled applications](PREINSTALLED_APPLICATIONS.md) — application roles, scope and catalog boundary.
- [Application catalog](../catalogs/preinstalled-applications.v1.json) — versioned machine-readable inventory.

## Transfer and system contracts

[The earlier seven-app Mora prototype](../prototype/mora-home.html) — retained as a reference while the unified shell evolves. Neither browser prototype is a native compositor or proof that kernel and hardware services are available.

## Command-line tools

[DuckOS Extended Terminal](EXTENDED_TERMINAL.md) documents the separate allowlisted user-space command environment, command registry, local configuration, bounded history, extension contract and security boundaries.

## Native workbench

[Native Reaper integration](REAPER_INTEGRATION.md) documents the process-isolated Reaper Studio launcher, static-check bridge and Duck Desktop panel.

## Desktop optimization

[Duck Desktop optimization](DESKTOP_OPTIMIZATION.md) documents the native user-space maintenance window, read-only audit, safe file organization, reversible per-user startup controls and the current compositor boundary.

## Product specification

[Preinstalled application suite](PREINSTALLED_APPLICATIONS.md) defines the seven default DuckOS application roles, their initial capability scope, boundaries and proposed cross-app workflows. The versioned inventory is available as [JSON](../catalogs/preinstalled-applications.v1.json) and validated against its [JSON Schema](../schemas/preinstalled-applications.v1.schema.json).

[Concrete Thump](CONCRETE_THUMP.md) — East Slavic ritual sample selection, local audio preview, prompt/profile export, and the Reaper timing-helper boundary.

## Normative standard

[Unified documentation and semantics standard](UNIFIED_DOCUMENTATION_STANDARD.md) defines the shared Ivan-VHS terminology, capability maturity, runtime states, verification outcomes, evidence rules and documentation acceptance criteria. It applies to new and materially revised documentation in this repository.

## Documentation rules

Describe behavior from source, build configuration, schemas and tests. Distinguish browser-local prototypes, executable reference contracts, partial integration, native implementation and future design. A catalog item, visual mock-up, schema or deployment plan is not proof of a shipped application, working driver or bootable OS.

