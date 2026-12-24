# ADR-0004 — One DAK product across desktop and phone

- **Status:** Accepted
- **Date:** 2026-12-23
- **Supersedes:** None
- **Related:** [Unified Desktop and Mobile Platform v1](../UNIFIED_DESKTOP_MOBILE_PLATFORM_V1.md)

## Context

The repository contains an active x86-64 PC boot/kernel path, a native Qt desktop host, a browser desktop, an Android/Compose companion shell, a PWA, a portable mobile C11 policy/runtime core, and an older separate mobile IPC build project. These parts had separate build roots and overlapping descriptions. A PC preview or an Android APK is not proof that either platform boots a complete DAK user session.

A single executable/kernel image cannot be used unchanged on x86-64 PC and ARM64 phones. Each target needs an architecture/platform adapter and hardware-specific boot/device support.

## Decision

DAK is one product with shared contracts and platform profiles:

- x86-64 PC boot and kernel remain under `boot/` and `kernel/`;
- portable system policies, runtime primitives and local IPC are canonical under `mobile-os/native/`;
- `mobile-dak/native/` composes domain adapters with the canonical system core;
- both `desktop-native/` and `mobile-dak/android/` consume that same composed native core;
- `mobile-dak/os/` remains a compatibility CMake entry, not an independent mobile OS implementation;
- the first practical phone target uses AOSP-compatible Android, Linux GKI and the device's vendor BSP/HAL until an exact phone is selected and qualified.

The Mora design tokens and app/session/capability semantics are shared. Native Qt, Compose and browser UI implementations remain platform adapters rather than duplicate product authorities.

## Consequences

- One authoritative C11 core is compiled for both desktop and Android frontends.
- Tests for the shared core run once from its canonical directory; desktop and Android still run their own platform tests.
- The current PC boot image is still Stage 1 and the current phone app is still a shell. This ADR does not upgrade either maturity claim.
- A direct DAK ARM64 kernel, a PC process/session kernel, device drivers, ROM signing and OTA are future implementation gates.
- Device-specific flashing is prohibited until a reference device and a complete recovery path have been selected.

## Verification

The decision is implemented by linking `mobile-os/native/` into `mobile-dak/native/`, which is consumed by desktop Qt and Android JNI builds. The canonical mobile CMake build owns policy/runtime/AnthemBus tests. GitHub Actions must run the shared-core, native desktop, Android and PC boot gates before merge.
