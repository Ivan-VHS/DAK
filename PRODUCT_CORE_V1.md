# DAK — One Native Operating System and One Mora Session

**Signature feature:** one traceable native platform path from firmware handoff through the DAK kernel, DABI64, user-space services and the Mora desktop/session shell.

## The recognizable system flow

**Boot → validate handoff → initialize kernel → expose versioned native contracts → start services → compose the Mora session → launch explicitly admitted applications.**

DAK is a modular monolith at the product and release level, not one privilege domain. Kernel mechanisms, ABI contracts, services, desktop and applications remain separately owned layers joined by one system graph.

## The product's defining core

- **Boot and kernel:** privileged machine state, memory, interrupts, execution and device foundations.
- **DABI64 / native contracts:** stable boundaries between kernel, drivers, services and applications.
- **Service layer:** IPC, files, settings, packages, notifications and lifecycle.
- **Mora:** the single desktop/session centre, consuming only capabilities that are actually implemented.
- **Application/workbench manifests:** discovery and explicit admission; source presence is not launch permission.
- **Federation:** peer products remain independent owners and exchange versioned contracts/artifacts.

## Canonical implementation authority

- [System architecture](ARCHITECTURE.md) — system graph, trust zones, Mora and platform boundaries.
- [Project hierarchy](project-hierarchy.v1.json) — canonical repository roots and ownership.
- [Portfolio integration map](federation/portfolio-integration-map.v1.json) — all 12 repositories, one signature feature per owner and explicit integrations.
- [Mora portfolio catalogue](federation/portfolio-app-catalog.v1.json) — user-facing workbench discovery policy.
- [Source snapshot registry](federation/repositories.v5.json) — pinned upstream revisions and provenance.

This document is the product identity card. It does not supersede the kernel/ABI specs, machine-readable registries, tests or maturity evidence.

## Portfolio ownership

Reaper owns language/compiler semantics; Pytyliki owns bounded processor evidence; OPlague owns device/driver evidence and approved lifecycle operations; VentuSample is the sole audio/DSP owner; SAM owns PR merge policy and its GitHub actuator; Builder-UPT owns explicitly confirmed local build planning. DIND/Noi, Potreby/Kungen and Kaskad remain their own domain products. DAK composes them through manifests and versioned interfaces—it does not clone their engines into the kernel.

## Non-negotiable boundaries

- Kernel authority never leaks into user-space presentation.
- No capability is advertised as available merely because a manifest or UI control exists.
- No imported project is automatically built, launched or executed.
- ABI and cross-repository schema changes require versioning and conformance tests.
- Boot, ABI, services, compositor/session and application milestones retain separate maturity labels.

## Current implementation truth

The kernel is an experimental x86_64 foundation. A validated early boot handoff and kernel groundwork do not prove a complete process kernel, production driver stack or fully integrated Mora session. Follow the exact implementation status and release evidence in the architecture and CI records.
