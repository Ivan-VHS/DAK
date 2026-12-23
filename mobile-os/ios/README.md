# DAK ANTHEM on iPhone — universal compatibility and dual-boot reality

**Status:** architecture and read-only compatibility registry; no iPhone DAK image or persistent iPhone boot selector is qualified.

This track addresses every iPhone generation without claiming that every generation can currently boot a replacement operating system. The supported product goal is universal device identification and honest compatibility reporting. Native dual boot is enabled only after a specific board, firmware build, boot path, kernel, driver set and recovery route pass physical-device qualification.

## Important platform boundary

iPhone Boot ROM is the hardware root of trust. Apple documents a cryptographic chain in which each boot stage verifies the next. An ordinary iOS app, PWA, App Store package or TestFlight build cannot replace iBoot, write a boot selector into immutable Boot ROM, or turn an iPhone into a generally dual-boot device.

The current registry therefore sets all of the following to false:

- native DAK dual boot enabled;
- persistent alternate-OS selector verified;
- DAK iPhone image verified;
- installer partition mutation;
- installer Secure Boot bypass.

Unknown model, board, SoC or firmware is always denied. No destructive or exploit-driven operation is part of the compatibility checker.

## Current compatibility classes

See [compatibility.v1.json](compatibility.v1.json) for machine-readable device families and evidence links.

| SoC family | iPhone examples | Current disposition |
|---|---|---|
| Pre-A5 / A4 | iPhone (1st gen), 3G, 3GS, 4 | Legacy hardware; no qualified DAK boot path |
| A5–A6 | 4S, 5, 5c | 32-bit BootROM research only; no DAK ARMv7 port |
| A7–A9 | 5s, 6 family, 6s family, SE (1st gen) | 64-bit BootROM research only; no qualified DAK image |
| A10–A11 | 7 family, 8 family, X | BootROM research only. iPhone 7/7 Plus is the first proposed lab reference because Project Sandcastle lists it as a limited experimental port |
| A12–A13 | XR, XS, 11 family, SE (2nd gen) | usbliter8 research is tethered; it is not a persistent DAK boot manager |
| A14–A20 Pro | iPhone 12 family through iPhone 18 Pro and iPhone Duo | No publicly validated DAK boot path in the reviewed evidence snapshot |

checkm8 is documented for A5–A11 devices. usbliter8 extends public BootROM research to A12/A13. Neither fact proves that a DAK kernel can initialize the device, preserve iOS, or show a persistent local boot menu after a normal restart. Project Sandcastle lists iPhone 7/7 Plus as beta devices, not production-ready DAK targets.

The registry includes iPhone 16e (A18), iPhone 17e (A19), iPhone Air/17 Pro (A19 Pro), and iPhone 18 Pro/Duo (A20 Pro) in the model-to-SoC map. Exact board IDs still have to be probed, not inferred from the marketing name.

For A14 and later, the registry does not claim that an exploit is theoretically impossible. It records that DAK has no reproducible, documented and qualified public boot path for those targets.

## Architecture

The iPhone workstream is separate from the existing AOSP/GKI mobile platform plan. iPhones do not provide a generic Android BSP/Treble HAL bundle, and DAK's current x86_64 Stage 1 kernel is not an iPhone ARM64 kernel.

A future port requires:

1. **Target Probe** — read-only model, SoC, board identifier, firmware build and boot-environment detection. Do not store ECID, serial number or account identifiers.
2. **Signed Target Registry** — exact board allowlists, SoC/ABI facts, evidence links, minimum firmware/build constraints and a signed release manifest. Unknown targets fail closed.
3. **ARM64 kernel port** — a separate iPhone arm64 target, exception vectors, MMU/page tables, timers, interrupt controller, scheduler, memory map and early console. A successful QEMU virt boot is architecture evidence, not iPhone hardware evidence.
4. **Board Support Layer** — per-board display, touch, storage, USB, power/thermal, audio, Wi-Fi, cellular and camera adapters. Each capability has unknown, research, implemented, tested or device-verified status.
5. **Boot Transport Adapter** — an evidence-backed, device-specific route. A tethered research path must be labelled tethered and must never be presented as a persistent local boot menu.
6. **Boot Selection Contract** — choose stock iOS or DAK only when the device's verified boot architecture actually supports both paths. Until then, the only guaranteed boot path is Apple's stock iOS chain.
7. **Recovery and Data Safety** — no partition writes, APFS resizing, boot metadata mutation or firmware operations in the initial probe. Preserve a stock restore path and validate backup/recovery before any future lab experiment.
8. **Release Qualification** — reproducible image, signature/provenance, board-specific tests, full hardware smoke, reboot/rollback evidence and independent security review.

## What dual boot must mean

A real local boot chooser must execute before either OS and must survive a normal power cycle. The selector must have a verified way to launch the stock iOS path and the DAK path, preserve device recovery, and avoid corrupting user data. A host-assisted temporary boot session is a research boot, not persistent dual boot.

No device in the current matrix meets this acceptance bar. Do not add an "Install second OS" button that flashes partitions or implies success.

## Universal delivery strategy

- **All iPhones with compatible iOS/Safari:** DAK ANTHEM companion/PWA, subject to Apple's app distribution and browser minimum-version rules. This is not a second OS.
- **A5–A11:** research documentation and target probe; no DAK installer.
- **A12–A13:** research documentation and target probe; no persistent boot claim.
- **A14 and later:** companion-only until a new boot path is independently documented and qualified.
- **Unknown/future devices:** deny by default; add a profile only with evidence.

## First engineering target

Use **iPhone 7 / 7 Plus (A10)** as a laboratory reference profile, not as a supported consumer installation target. Its purpose is to validate target identification, ARM64 boot instrumentation, board documentation and recovery requirements while keeping all operations read-only. Only after those foundations pass may a dedicated lab boot experiment be separately reviewed.

## Verification

From the repository root:

```sh
python3 mobile-os/ios/verify_compatibility.py
python3 -m unittest discover -s mobile-os/ios/tests -v
```

The verifier checks the registry's structural invariants and prints a fail-closed summary. It does not contact or modify an iPhone.

## Evidence snapshot

- Apple Secure Boot: https://support.apple.com/en-lamr/guide/security/secb3000f149/1/web/1
- CERT/CC SecureROM advisory (A5–A11): https://kb.cert.org/vuls/id/941987/
- Project Sandcastle device status: https://projectsandcastle.org/status
- usbliter8 research repository (A12/A13): https://github.com/JoshAtticus/usbliter8
- Apple iPhone 16e specifications (A18): https://support.apple.com/en-us/122208
- Apple iPhone 17e announcement (A19): https://www.apple.com/newsroom/2026/03/apple-introduces-iphone-17e/
- Apple iPhone 17 specifications (A19): https://support.apple.com/en-us/125089
- Apple iPhone Air (A19 Pro): https://www.apple.com/iphone-air/
- Apple Intelligence device list (includes iPhone Duo and A20 Pro): https://www.apple.com/apple-intelligence/
- Apple iPhone 18 Pro announcement (A20 Pro): https://www.apple.com/newsroom/2026/09/apple-debuts-iphone-18-pro-and-iphone-18-pro-max/

The registry is an evidence snapshot dated 2026-12-23. New research does not automatically enable installation: every new profile requires review, a signed evidence update and physical-device qualification.
