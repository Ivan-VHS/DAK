# DAK — Ecosystem Boundary Contract

**Status:** architectural boundary policy, 2026-12-16. This document describes ownership and integration rules; it does not imply that planned kernel or desktop capabilities are already implemented.

## Product responsibility

DAK owns the operating-system foundation: boot and platform bring-up, kernel services, native ABI and driver contracts, user-space system services, package/capability policy, and the Mora desktop/session shell.

## DAK owns

- Boot flow, kernel memory/process/scheduling primitives, interrupts, VFS, and system-call boundaries.
- Native application ABI, runtime and driver interfaces, platform capability declarations, and compatibility policy.
- User-space services required by the operating system.
- Mora desktop shell, session presentation, system settings, application catalogue, and validated launch integration.
- First-party system applications whose responsibility is genuinely operating-system-level.

## DAK does not own

- Reaper language or compiler semantics.
- Product-specific engines and domain state owned by Pytyliki, OPlague, VentuSample, Kaskad, MEMENTO, Ynifed, or Kungen.
- General hardware benchmarking — Pytyliki owns measurement and characterization.
- Driver-package analysis and host-side compatibility evidence — OPlague owns those workflows.
- Audio production or DSP — VentuSample is the sole audio-domain owner.
- GitHub merge policy and PR queue orchestration — SAM owns those workflows.

## Approved integration boundaries

| Peer | Permitted exchange | Ownership rule |
|---|---|---|
| Reaper | Versioned target ABI, object format, loader/runtime and capability contracts | DAK owns platform semantics; Reaper owns compiler semantics and code generation |
| Pytyliki | Host capability snapshots and platform facts through documented schemas | Measurement results never replace kernel capability checks |
| OPlague | Device and driver ABI metadata plus supported host interfaces | OPlague must not bypass DAK/host driver policy |
| Workbench applications | Versioned app manifests, entrypoints, capability declarations and runtime requirements | Each application repository owns its own domain logic |
| VentuSample | Optional audio-device capability interfaces | DAK owns device/system access, VentuSample owns audio processing |

These are integration boundaries, not claims that each adapter is already implemented.

## Mora application admission

A manifest is descriptive input, not execution authority. Before Mora launches an application, the platform must validate its schema version, identity, entrypoint, platform/runtime requirements, declared capabilities, and policy permissions. Unsupported or unknown requirements must fail closed with an actionable diagnostic. A browser preview or host-side Python shell is not evidence of a complete native DAK session.

## Naming and compatibility

DAK is the canonical product name. Historical path names or identifiers must not be propagated into new public contracts. Rename existing source paths only after a repository-wide reference audit, a compatibility/migration map, and build/test verification; do not break boot or tooling entrypoints for cosmetic cleanup.

## Cross-repository change gates

1. Every shared ABI, manifest, or service contract has one owner and an explicit version.
2. Kernel, user-space, host preview, and browser surfaces are labelled separately.
3. Privileged operations are capability-gated and tested at the narrowest boundary.
4. Boot, kernel, ABI, and launch changes include relevant smoke/regression evidence.
5. An application integration cannot claim native support until the actual native runtime and required capabilities have been verified.
6. Build artifacts and release evidence identify the source commit and target configuration.

## Change acceptance

A cross-project change is ready only when the DAK owner is explicit, the contract is versioned, capability checks and failure paths are tested, the kernel/host boundary remains clear, supported boot and application paths remain reproducible, and user-facing claims match verified behavior.
