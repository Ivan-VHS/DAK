# Mora ecosystem workbench map

This document records the shared Mora integration boundary for the Ivan-VHS repositories.

## Host and project ownership

DAK owns the Mora desktop host. Each project owns its domain model, canonical data, lifecycle rules, validation and persistence. A Mora workbench is a presentation and navigation surface; it does not become the owner of a project's source files or runtime.

The host consumes the [external workbench registry](../federation/mora-external-workbenches.v1.json). The registry points to each upstream integration contract. It does not fetch remote code, install dependencies, or launch a project by itself.

## Repository coverage

| Repository | Mora role | Integration status |
|---|---|---|
| DAK | Desktop host, shell and application catalogue | Host implementation present |
| Pytyliki | Processor and bounded-analysis workbench | Existing app manifest and adapter contract |
| Reaper | Language and developer workbench | Existing app manifest and adapter contract |
| OPlague | Read-only device and driver evidence workbench | Existing app manifest and adapter contract |
| VentuSample | Offline audio and sample-generation workbench | Existing app manifest and adapter contract |
| Kaskad | Mathematical research atlas | Panel-only contract specified |
| Ynifed | Decision-context archive | Panel-only contract specified |
| MEMENTO | RIFT attention workspace | Panel-only contract specified |

The Kaskad research atlas is separate from the Kaskad K3 bounded calculator panel described inside the Pytyliki workbench. They have different repository ownership and capabilities.

## Shared presentation contract

New Mora workbench surfaces inherit the shell's semantic tokens through `MORA_THEME_MODE`, support reduced motion and preserve responsive reflow. Their visual target is the warm boutique/editorial reference: linen and ivory reading surfaces; espresso, cocoa and taupe structure; sand and champagne materials; restrained burgundy and clay accents; soft diffuse lighting; matte finishes; and low visual noise.

The visual reference is a design target for the new panels, not evidence that every native adapter already renders or passes contrast checks. Existing project-specific product accents remain subordinate semantic signals and must not be recoloured blindly.

## Security and activation

- Registry entries are metadata, not executable instructions.
- Remote content loading, browser-side process launch and automatic execution are disabled.
- New Kaskad, Ynifed and MEMENTO entries are panel-only contracts with no executable entry point.
- A future native adapter requires a local trusted checkout, an explicit application-ID allowlist, path validation beneath the checkout, a fixed argument vector, user confirmation and independent tests.
- Each project's own contract remains authoritative for writes, data ownership, evidence and lifecycle.

## Validation

Validate every new descriptor against [mora-workbench.v1.schema.json](../schemas/mora-workbench.v1.schema.json). Keep each integration at `specified` until the host panel, adapter behavior, accessibility states and data boundaries have repeatable tests.

## Reciprocal capability mesh

All seven external workbench descriptors now point to their owner-maintained peer profile in the [eight-repository mesh](IVAN_VHS_EIGHT_REPOSITORY_MESH_V1.md). The mesh defines reciprocal exchange contracts; it does not activate remote content loading or external process execution. Keep each link at `not_verified` until its producer/consumer adapters and pair-level tests are present.
