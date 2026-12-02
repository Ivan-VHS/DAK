# DuckOS documentation

## Desktop and application interfaces

[Mora unified desktop](../mora/index.html) is the current browser shell and system-control surface. [Mora shell implementation](MORA_SHELL.md) documents Reaper desktop policy, virtual workspaces, command palette, host inspection and native boundaries. [Native runtime](NATIVE_RUNTIME.md) documents the C/X11 compositor, UID capability broker, process/session host, allowlisted terminal, driver-module bridge, Reaper interpreter integration and Debian Live recipe. Its application and native-service boundaries are described in [Mora shell and native integration](MORA_INTEGRATION.md). The [Mora Boost and OPlague gaming integration](GAMING_PERFORMANCE_INTEGRATION.md) describes measured telemetry, reversible Windows sessions and the future native bridge contract. [Illidia](ILLIDIA.md) documents the local game catalogue, external runtime launch and current compatibility boundaries.

[Unify manual transfer format v1](UNIFY_TRANSFER_FORMAT_V1.md) specifies the bounded JSON file used for manual tab, clip and selected-setting transfer in the earlier browser prototype. Its schema is [unify.transfer.v1.schema.json](../schemas/unify.transfer.v1.schema.json).

## Project catalogue and ownership

[1,000-program catalogue integration](PROGRAM_CATALOGUE_INTEGRATION.md) assigns ownership and integration boundaries across Pytyliki, Reaper, OPlague, VentuSample and DuckOS. Its machine-readable source is [ivan-vhs-program-adoption.v1.json](../manifests/ivan-vhs-program-adoption.v1.json), validated against [its schema](../schemas/ivan-vhs-program-adoption.v1.schema.json).

The ownership catalogue is an architecture/adoption contract. It does not assert that 1,000 upstream packages are copied, installed or implemented.

[The current Mora shell](../mora/index.html) — unified DuckOS desktop with a searchable start menu, workspaces, Dock, Duck Files, a constrained local terminal, settings, quick controls, notifications and the existing app catalogue.

[Interactive Mora workspace](MORA_INTERACTIVE_WORKSPACE.md) documents Duck Files, the virtual filesystem, terminal command limits, RU/UK/EN localization, workspace shortcuts, notifications and the explicit boundary between browser UI and native DuckOS services.

[Console navigation and content rights](CONSOLE_AND_CONTENT_RIGHTS.md) documents TV-mode controller input, directional focus, A/B/X/Y actions, audio cues, Ed25519 entitlements, home-device/profile scope, package integrity, user-content attribution, transfer rules, capture-policy maturity and the local audit chain.

[Preinstalled application suite](PREINSTALLED_APPLICATIONS.md) defines the seven first-party web app identities, their prototype scope, boundaries and proposed cross-app workflows. The versioned inventory is [preinstalled-applications.v1.json](../catalogs/preinstalled-applications.v1.json), validated against [its JSON Schema](../schemas/preinstalled-applications.v1.schema.json).

## Windows compatibility

[Windows compatibility runtime](WINDOWS_COMPATIBILITY.md) documents the Wine/Proton/DOSBox host CLI, Wine prefix management, Winetricks component allowlist, Mora command builder and unsupported platform boundaries.

## Command-line tools

[DuckOS Extended Terminal](EXTENDED_TERMINAL.md) documents the separate allowlisted user-space command environment, command registry, local configuration, bounded history, extension contract and security boundaries.

## Command-line tools

[DuckOS Extended Terminal](EXTENDED_TERMINAL.md) documents the separate allowlisted user-space command environment, command registry, local configuration, bounded history, extension contract and security boundaries.

## Native workbench

[Native Reaper integration](REAPER_INTEGRATION.md) documents the process-isolated Reaper Studio launcher, static-check bridge and Duck Desktop panel.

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

## Desktop runtime

- [Fifteen system utilities, numbered launcher, package trust, A/B and hardware bench contracts](DESKTOP_RUNTIME.md)
