> **Authority:** This is a subordinate device/platform specification. Portfolio order and status are governed by DAK-006 and DAK-007 in the sovereign roadmap. Device port, emulator, Android app and bootable ROM evidence are separate. iPhone target statements remain research-only unless independently requalified.

# DAK Mobile OS Target and Release Specification

This roadmap separates the first bootable platform from the 13 user-facing intelligent features. Time estimates are intentionally not assigned until a target phone, BSP and engineering baseline are selected.

| Stage | Goal | Exit evidence |
|---|---|---|
| M0 | Product boundary and policy core | DAK Mobile OS tree, contracts, strict C11 host tests |
| M1 | Reference device selection | Exact model/codename, unlock and restore proof, kernel/BSP provenance |
| M2 | Base platform build and boot | Reproducible platform build, boot log, hardware smoke record |
| M3 | Core mobile services | Service registry, IPC, permissions, power/process/storage integration |
| M4 | Mora Mobile and SystemUI | Touch, notifications, lock screen, navigation, accessibility tests |
| M5 | Adaptive UX wave | Context quiet, focus capsule, one-hand and simplicity profiles |
| M6 | Resource and file wave | Outbox, power budget, ghost collections and hibernation adapters |
| M7 | Privacy and intelligence wave | Privacy audit, sandbox, local vision, color engine, subscription ledger |
| M8 | Release engineering | AVB, signing, A/B OTA, recovery, SBOM and rollback evidence |
| M9 | Device qualification | CTS/VTS, battery/thermal/radio tests, physical device dogfooding |

## Separate iPhone workstream

The iPhone target is not an AOSP/GKI device port and must not be folded into the generic Android reference-device milestone. Its current evidence and fail-closed SoC registry are in [mobile-os/ios/README.md](../ios/README.md). The first lab reference is iPhone 7/7 Plus (A10) for read-only target identification and architecture bring-up only; a consumer dual-boot target is not qualified. A12/A13 remain tethered research-only, while A14 and later remain companion-only until a reproducible boot path is independently verified.

## Delivery waves

**Wave 0 — boot foundation:** selected target, kernel/vendor baseline, boot chain, connectivity and recoverability.

**Wave 1 — adaptive UX:** one-hand mode, focus capsule, simplicity mode, subscription ledger and context profiles.

**Wave 2 — system management:** outbox, background budgets, virtual collections and app hibernation.

**Wave 3 — trust and local intelligence:** privacy audit, sandbox, offline OCR/translation and adaptive color profile.

## Rollout rules

- Build on one reference device first; do not multiply device ports before the first port is stable.
- Feature flags must be user-visible and reversible.
- Track opt-outs, false positives, wakeups, CPU time, battery impact and network bytes locally.
- Tune thresholds before removing a feature that users frequently disable.
- Mark each function as policy-core, adapter-in-progress, platform-integrated or device-verified. Never use a stronger status without evidence.
- A PWA/APK, host CTest pass or emulator screenshot cannot be presented as a bootable phone ROM.
