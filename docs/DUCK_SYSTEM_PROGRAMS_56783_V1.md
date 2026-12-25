# Duck system programs — 56,783-program target v1

## Objective

Build a coherent catalogue of **56,783 distinct system and basic operating-system programs** for Duck, with Pytyliki responsible for qualified native mechanisms and Duck retaining ownership of every OS-specific integration and privilege decision.

The number is a delivery target, not a claim that 56,783 programs already exist. A filename, catalogue row, alias, parser fixture or wrapper does not count as a program.

## What counts as a delivered program

An item is counted only when it has one canonical owner and source, a stable identifier, an explicit input/output contract, declared effects, bounded dependencies/resources, regression tests, a reproducible build artifact, and an installation/integration path. It enters the delivered count only after Duck integration; release claims additionally require target-specific verification.

The catalogue is organized into these domains:

- boot, platform discovery and early initialization;
- kernel core, syscalls, physical/virtual memory and processor/scheduler mechanisms;
- processes, threads, lifecycle, IPC and service discovery;
- VFS, filesystems, block storage, networking and protocol support;
- device inventory, driver contracts, security, capabilities and audit;
- services, daemons, shell/CLI tools, logs, diagnostics and monitoring;
- packages, updates, backup, recovery, integrity and maintenance;
- power/thermal observation, virtualization, compatibility and developer tooling;
- desktop/session support, system applications, localization, accessibility and verification.

The machine-readable target and counting rules are in `catalogs/duck-system-programs-56783.v1.json`.

## First Pytyliki source slice

The first integration contract is `integrations/pytyliki/duck-system-primitives.v1.json`. It points to the 16-function Pytyliki Core v1 source module in the companion repository. Those functions cover checked arithmetic, bit manipulation, explicit memory views, UTF-8 validation and caller-owned atomics.

They are **source functions, not standalone programs**. The current Pytyliki frontend can parse and type/effect check the bounded Core v1 syntax, but it does not emit an object, link or execute the functions. The integration therefore contributes zero to the installed-program count until the compiler/backend, ABI bridge, Duck enforcement and target verification gates are complete.

## Language ownership and trust boundaries

- Pytyliki owns native, bounded mechanisms and target-specific implementations.
- Duck owns boot, kernel, syscall, capability enforcement, services and OS integration.
- Reaper owns general OS policy and orchestration; Pytyliki source must not bypass that policy.
- Imported or checked source is never auto-executed.
- User-mode, service, and kernel execution are separate maturity and privilege stages.
- The existing `integrations/pytyliki/dak-platform.v1.json` remains default-deny and read-only. This task does not grant driver binding, MMIO, DMA, firmware writes, power changes, process creation, network access or mount authority.

## Current baseline

- Target requested: **56,783 programs**.
- New Pytyliki source functions in the first slice: **16**.
- Source-check status: pending the Pytyliki pull-request CI result.
- Executable Pytyliki programs delivered: **0**.
- Programs installed into Duck: **0**.

This baseline is intentionally conservative. It creates a build-checked source entry point and a versioned Duck integration contract without pretending that code has been compiled or installed into a running OS.

## Acceptance gates

1. Pytyliki frontend and module source checks pass in CI.
2. The Pytyliki source subset gains control flow, module/import and ownership/effect semantics before growing system logic beyond v1 limits.
3. A qualified compiler emits deterministic x86_64 objects and relocations; link output is reproducible.
4. The native/DABI64 boundary has fixed-width layouts, negative tests and ABI parity evidence.
5. Duck revalidates every privileged request at the kernel boundary.
6. Relevant QEMU boot, process, service, memory-safety and syscall tests pass for the declared target.
7. Each program has its own source, contract, tests and installation record before it enters the delivered count.
