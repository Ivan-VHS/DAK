# DuckOS documentation

## Illidia game library and launcher

[Illidia universal game library and launcher](ILLIDIA_GAME_LAUNCHER.md) documents the local SQLite library, Steam/Epic/GOG manifest adapters, custom executable registration, signature/hash review, launch profiles and host-side process controls. The browser Mora panel is a status surface and is not yet connected to an authenticated native launcher service.

## Native architecture and execution plan

[Native transition architecture: Mora to DuckOS](NATIVE_TRANSITION_ARCHITECTURE.md) is the coordinated engineering baseline for the eleven native workstreams. It defines target layer boundaries, shared capability/IPC/audit/transaction contracts, subsystem acceptance gates, dependency order, CI and release evidence. It is an architecture specification, not evidence that the native subsystems are already implemented.

## Desktop and application interfaces

[Mora unified desktop](../mora/index.html) is the current browser shell and system-control surface. Its neutral application discovery hub, **Mora Commons**, is documented in [Mora Commons](MORA_COMMONS.md). Its application and native-service boundaries are described in [Mora shell and native integration](MORA_INTEGRATION.md). The [Mora Boost and OPlague gaming integration](GAMING_PERFORMANCE_INTEGRATION.md) describes measured telemetry, reversible Windows sessions and the future native bridge contract.

[Native executable runtime](NATIVE_EXECUTABLE_RUNTIME.md) documents the host process manager, Windows/Wine/DOSBox/QEMU paths, launch approval and the native-kernel boundary.

[Unify manual transfer format v1](UNIFY_TRANSFER_FORMAT_V1.md) specifies the bounded JSON file used for manual tab, clip and selected-setting transfer in the earlier browser prototype. Its schema is [unify.transfer.v1.schema.json](../schemas/unify.transfer.v1.schema.json).

## Project catalogue and ownership

[1,000-program catalogue integration](PROGRAM_CATALOGUE_INTEGRATION.md) assigns ownership and integration boundaries across Pytyliki, Reaper, OPlague, VentuSample and DuckOS. Its machine-readable source is [ivan-vhs-program-adoption.v1.json](../manifests/ivan-vhs-program-adoption.v1.json), validated against [its schema](../schemas/ivan-vhs-program-adoption.v1.schema.json).

The ownership catalogue is an architecture/adoption contract. It does not assert that 1,000 upstream packages are copied, installed or implemented.

[The current Mora shell](../mora/index.html) — unified home screen, seven first-party app identities and eight system tools, including Mora Commons, with local intent, preference, recovery, file-inspection and Mora Boost/OPlague entry points.

[Preinstalled application suite](PREINSTALLED_APPLICATIONS.md) defines the seven first-party web app identities, their prototype scope, boundaries and proposed cross-app workflows. The versioned inventory is [preinstalled-applications.v1.json](../catalogs/preinstalled-applications.v1.json), validated against [its JSON Schema](../schemas/preinstalled-applications.v1.schema.json).

## Windows compatibility

[Windows compatibility runtime](WINDOWS_COMPATIBILITY.md) documents the Wine/Proton/DOSBox host CLI, Wine prefix management, Winetricks component allowlist, Mora command builder and unsupported platform boundaries.

## Product specification

## DuckOS system contracts

## Katyuhen ecosystem

[Katyuhen](KATYUHEN_ECOSYSTEM.md) is the shared directory and federation contract for DuckOS/Mora, Reaper, OPlague, Pytyliki and VentuSample. The canonical project graph is [ecosystem/katyuhen.v1.json](../ecosystem/katyuhen.v1.json); Mora exposes it through the Katyuhen system panel.

## Personal application suite

[Mora Personal Suite](PERSONAL_SUITE.md) describes fifteen local-first apps, their shared profile, privacy boundaries, cross-app actions and current browser-shell maturity. The machine-readable inventory is [personal-suite.v1.json](../catalogs/personal-suite.v1.json), with [JSON Schema](../schemas/personal-suite.v1.schema.json).

## Normative standard

## Normative standards and validation

[Engineering Evolution Framework](ENGINEERING_EVOLUTION_FRAMEWORK.md) defines the 20-domain evidence-led improvement model. [Repository-wide implementation directives](REPOSITORY_EVOLUTION_DIRECTIVES.md) preserves the 20 requested directions and maps them to testable engineering outcomes across all five repositories. The canonical manifest and schema are [`engineering-evolution.v1.json`](../engineering-evolution.v1.json) and [`engineering-evolution.v1.schema.json`](../schemas/engineering-evolution.v1.schema.json).

## Documentation rules

Describe current behavior from the source, build configuration and tests. Mark designs and future work as specified or planned; do not present them as implemented. Keep kernel, boot, driver, runtime, graphics and desktop claims tied to concrete source paths and reproducible verification evidence.

This index is a documentation entry point. It does not itself assert that any particular subsystem is implemented or absent.

## Windows application compatibility

[Windows compatibility foundation](WINDOWS_COMPATIBILITY.md) documents PE inspection, isolated prefix profiles, CLI diagnostics and implementation status against the 66-point specification. [DuckBridge](DUCKBRIDGE.md) adds local runtime inventory and structured dry-run plans for compatible backends; neither layer starts a target process.


## Cross-project engineering

- [Engineering Evolution Framework](ENGINEERING_EVOLUTION_FRAMEWORK.md) — the versioned 20-domain contract, 40 engineering practices and evidence-led adoption cycle.
- [Repository-wide implementation directives](REPOSITORY_EVOLUTION_DIRECTIVES.md) — the 20 requested directions, their project applicability, dependency rules and testable outcomes.
- [Machine-readable contract](../engineering-evolution.v1.json) and [JSON Schema](../schemas/engineering-evolution.v1.schema.json), validated by [the repository tool](../tools/validate_engineering_evolution.py).
