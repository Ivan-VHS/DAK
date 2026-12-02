# DuckOS documentation

The root [README](../README.md) is the first-stop guide for the current project boundary, Mora browser preview, clone/test/build commands, application catalogue and maturity. This index links to the maintained architecture and integration contracts.

## Desktop and application interfaces

- [Mora unified desktop](../mora/index.html) — current browser shell source and local preview entry point.
- [Mora Commons](MORA_COMMONS.md) — neutral application discovery and catalogue experience.
- [Mora shell and native integration](MORA_INTEGRATION.md) — browser-local behavior versus native host capabilities.
- [Mora Design System](../MORA_DESIGN_SYSTEM.md) — canonical black/white/yellow palette and interaction tokens.
- [Mora Boost and OPlague gaming integration](GAMING_PERFORMANCE_INTEGRATION.md) — hardware evidence, reversible Windows sessions and future bridge scope.
- [Preinstalled application suite](PREINSTALLED_APPLICATIONS.md) — product roles and declared capability boundaries.
- [Earlier Mora prototype](../prototype/mora-home.html) — retained reference implementation; not a native desktop compositor.

## Native platform and developer tools

## Security doctrine

[BAV Defender Doctrine — Red Sparrow](BAV_DEFENDER_DOCTRINE.md) defines the versioned content-safety policy and review boundaries. It is specified; no running antivirus engine or native enforcement is claimed.

## Visual design

## Versioned contracts and utilities

- [Unify transfer format v1](UNIFY_TRANSFER_FORMAT_V1.md) — bounded JSON transfer contract for supported settings and content.
- [Hardware inventory schema](../schemas/hardware-inventory.v1.schema.json) — bounded local device-inventory records.
- [Preinstalled applications schema](../schemas/preinstalled-applications.v1.schema.json) — versioned application catalogue structure.
- [Base application catalogue](../catalogs/dak-base-applications.v1.yaml) — proposed package catalogue, not a boot-image manifest.
- [Engineering evolution framework](ENGINEERING_EVOLUTION_FRAMEWORK.md) — maturity states, architecture evolution and measurable completion criteria.
- [Unified documentation and semantics standard](UNIFIED_DOCUMENTATION_STANDARD.md) — capability maturity, runtime states, evidence and documentation terminology.

[The current Mora shell](../mora/index.html) — unified home screen, seven first-party app identities and ten system tools, including Mora Commons, with local intent, preference, recovery, file-inspection and Mora Boost/OPlague entry points.

~~~sh
npm test
python -m pip install -e .
python -m pip install jsonschema pyyaml
python -m unittest discover -s tests -v
python tools/validate_app_catalog.py
python tools/validate_engineering_evolution.py
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
~~~

## Command-line tools

[DuckOS Extended Terminal](EXTENDED_TERMINAL.md) documents the separate allowlisted user-space command environment, command registry, local configuration, bounded history, extension contract and security boundaries.

## Native workbench

[Beelzebub AV](BEELZEBUB_AV.md) documents the separate Java 17+ file scanner, local indicator catalog, selected-folder WatchService, reversible quarantine and explicit kernel-protection boundaries.

[Native Reaper integration](REAPER_INTEGRATION.md) documents the process-isolated Reaper Studio launcher, static-check bridge and Duck Desktop panel.
[Reaper migration roadmap](REAPER_MIGRATION.md) records the exact source inventory, compiler gaps, target decisions and bootable-kernel acceptance gates. The machine-readable status is [reaper-migration.v1.json](../duckos/reaper-migration.v1.json), validated by tools/validate_reaper_target.py.

## Desktop optimization

[Duck Desktop optimization](DESKTOP_OPTIMIZATION.md) documents the native user-space maintenance window, read-only audit, safe file organization, reversible per-user startup controls and the current compositor boundary.

## Product specification

[Preinstalled application suite](PREINSTALLED_APPLICATIONS.md) defines the seven default DuckOS application roles, their initial capability scope, boundaries and proposed cross-app workflows. The versioned inventory is available as [JSON](../catalogs/preinstalled-applications.v1.json) and validated against its [JSON Schema](../schemas/preinstalled-applications.v1.schema.json).

## Normative standards

[Unified documentation and semantics standard](UNIFIED_DOCUMENTATION_STANDARD.md) defines the shared Ivan-VHS terminology, capability maturity, runtime states, verification outcomes, evidence rules and documentation acceptance criteria. It applies to new and materially revised documentation in this repository.

[DuckOS interaction and ergonomics standard](ERGONOMICS_AND_INTERACTION_STANDARD.md) defines motor, visual, cognitive, keyboard, window, accessibility, error-recovery, latency, privacy and measurement requirements for Mora and native applications.

## Security architecture

[BAV Security Bundle v1](BAV_SECURITY_BUNDLE_V1.md) specifies the signed declarative .bav detection-policy format, trust boundaries, planned scanner/broker/quarantine services, anti-rollback requirements and verification gates. Its [JSON Schema](../schemas/bav-security-bundle.v1.schema.json) validates bundle structure only; it does not verify signatures or scan files.

## Documentation rules

Describe implemented behavior separately from designs and roadmaps. A browser panel is not a native service; a catalogue item is not a packaged application; a process launch is not kernel integration; a device snapshot is not driver installation; and a boot contract is not a bootable image.

This index is a documentation entry point. It does not itself assert that any particular subsystem is implemented or absent.

## Windows application compatibility

[Windows compatibility foundation](WINDOWS_COMPATIBILITY.md) documents PE inspection, isolated prefix profiles, CLI diagnostics and implementation status against the 66-point specification. [DuckBridge](DUCKBRIDGE.md) adds local runtime inventory and structured dry-run plans for compatible backends; neither layer starts a target process.


## Capability completeness standard

[Engineering Evolution and Capability Completeness Standard](ENGINEERING_EVOLUTION_FRAMEWORK.md) — canonical vocabulary, maturity states, measurable acceptance gates, architecture and extension rules, compatibility and release criteria.

## Native implementation planning

- [Native implementation roadmap](IMPLEMENTATION_ROADMAP.md) — staged gates from the host-tested boot handoff through firmware bring-up, memory, scheduling, process isolation, IPC, drivers, storage, native desktop and image qualification.
- [Implementation status](IMPLEMENTATION_STATUS.md) — current delivered/partial boundaries with source and test evidence.
- [System services and application experience standard](SYSTEM_SERVICES_AND_APPLICATIONS_STANDARD.md) — lifecycle, least privilege, IPC, resource budgets, app sandboxing, accessibility, focus/notifications, recovery and BAV artifact policy. Reaper contracts are reference policy; native enforcement remains separately gated.
