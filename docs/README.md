# DAK documentation

The root [README](../README.md) is the system entry point. It separates the kernel boot foundation, Reaper policy contracts, host-native applications and the federated source payload. The [visual gallery](../README.md#mora-and-ecosystem-ui-gallery) distinguishes legacy browser-preview images from peer workbench screenshots; it explicitly does not present those images as captures of the newer native Mora shell.

## Current state and evidence

- [Implementation status](IMPLEMENTATION_STATUS.md) — delivered, partial and pending subsystems with source/test evidence.
- [Implementation roadmap](IMPLEMENTATION_ROADMAP.md) — dependency-ordered native implementation stages.
- [Architecture](ARCHITECTURE.md) — system layers, ownership and dependency direction.
- [Kernel architecture v2](DAK_KERNEL_ARCHITECTURE_V2.md) — intended machine authority and subsystem contracts.
- [Core subsystem MVP](CORE_MVP_V1.md) — Reaper reference-policy contracts and native-enforcement boundary.
- [Engineering governance](ENGINEERING_GOVERNANCE_V1.md) — documentation source of truth, verification and release rules.
- [Architecture Decision Records](adr/README.md) — durable decisions.

## Boot and kernel

- [Bootable Stage 1 image](BOOTABLE_IMAGE.md) — firmware paths, image build, QEMU BIOS/UEFI checks and present kernel limits.
- [Boot tooling](../boot/README.md) — build/test scripts and pinned bootloader toolchain.
- [Native kernel contracts](NATIVE_KERNEL_CORE_V1.md) — current native contract scope and enforcement gaps.
- [x86-64 exception handling](X86_64_EXCEPTION_HANDLING.md) — IDT and exception-entry progress.
- [Mathematical invariants](../math/README.md) — selected kernel and computational invariants.

## Desktop and host services

- [DAK Desktop](DAK_DESKTOP.md) — host-native Qt shell, application catalogue and browser-reference distinction.
- [Native Mora integration](MORA_INTEGRATION.md) — Qt application, top-level host windows and native-service boundary.
- [Host hardware services v1](DAK_HOST_HARDWARE_V1.md) — host-side GPU, device, controller, audio and inference adapters.
- [DABI64 Desktop Host v1](DABI64_DESKTOP_HOST_V1.md) — versioned host/desktop ABI boundary.
- [Interaction and ergonomics standard](ERGONOMICS_AND_INTERACTION_STANDARD.md) — accessibility, focus, input, privacy and usability evidence.

## Reaper policy and native system services

- [System services v1](DAK_SYSTEM_SERVICES_V1.md) — installer, driver runtime, package manager, updates and audit contracts; current decisions remain plan-only until privileged providers exist.
- [Reaper integration](REAPER_INTEGRATION.md) — pinned toolchain and host workbench integration.
- [Reaper/Pytyliki migration program](REAPER_PYTYLIKI_ONLY_MIGRATION_PROGRAM.md) — source ownership and native migration gates.
- [BAV Security Bundle](BAV_SECURITY_BUNDLE_V1.md) — declarative format and planned service boundary; schema validation is not malware scanning or signature verification.

## Ecosystem and release

- [Repository federation](REPOSITORY_FEDERATION.md) — pinned peer repositories, licenses and synchronization boundaries.
- [Ecosystem integration](ECOSYSTEM_INTEGRATION.md) — inter-project interfaces and maturity.
- [Release edition](RELEASE_EDITION.md) — packaged source, host tools, reproducible build evidence and preview limits.
- [Licensing status](LICENSING_STATUS.md) — no root-level DAK license grant; peer projects retain independent licenses.
- [Dependencies](../DEPENDENCIES.md) — host toolchain and pinned inputs.

## Documentation rule

Describe behavior from source, build configuration, schemas, tests and CI. A Reaper reference contract is not kernel enforcement. A host-native Qt window is not a kernel compositor. A browser demo is not a native desktop. A host adapter is not a kernel driver. A built ISO is not a boot result unless the relevant QEMU gate passes.
