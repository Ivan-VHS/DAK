# DAK — Universal Phone Compatibility v1

**Decision:** support is developed as a portfolio of phone profiles, not around one forever-reference device. The compatibility target covers Android phones across vendors, chipsets, screen sizes and generations, plus an iPhone companion experience. A universal phone OS binary is not a realistic hardware contract.

## What “all phones” means

DAK has one shared product, native policy/runtime core, application identity, capability model and Mora experience. Every hardware family gets a small versioned profile describing its boot chain, SoC, kernel, vendor interfaces, drivers and tested features.

There are four support levels. A device is listed at the highest level for which evidence exists; it is never promoted on the strength of a successful app install alone.

| Level | User experience | Acceptance evidence |
|---|---|---|
| **P0 — Companion** | DAK ANTHEM app or PWA runs on the existing phone OS. Hardware and background capabilities stay within the host OS permissions and APIs. | Install/launch, UI, storage and permission regression on the actual OS/API/ABI. |
| **P1 — Generic Android system** | A DAK system userspace/profile is validated over an Android Generic System Image (GSI) on a Treble-compatible device. This is a system-image compatibility tier, not proof that every device feature works. | Unlocked bootloader, full Treble compliance, correct architecture/partition variant, successful boot, VINTF/vendor interface validation, CTS/VTS/GSI tests and a tested restore path. |
| **P2 — Device port** | A device-specific DAK release with its own board configuration, vendor modules/HAL integration, graphics, modem, camera, audio, power and recovery support. | Exact model/codename/SoC, reproducible build, signed image, boot/recovery/rollback, hardware feature tests, SELinux enforcing, CTS/VTS where applicable and battery/thermal regressions. |
| **P3 — Maintained release** | Regularly updated, supported DAK release for that exact device profile. | Release signing, OTA/A-B or equivalent safe update, rollback, security update policy, reproducible artifact and maintained physical-device CI/evidence. |

A phone may support P0 while remaining ineligible for P1/P2. The user must never be offered a flash package for an unqualified device.

## Android coverage strategy

### Broad first-party app coverage

The current Android app has `minSdk 26` and builds native libraries for `arm64-v8a` and `x86_64`. Therefore, the checked-in APK configuration does **not yet cover every Android ABI**. P0 coverage must be tracked by Android API level, ABI and feature availability. Add an ABI only after the JNI/native dependency graph builds and passes tests for it. The PWA is a separate fallback; it is not equivalent to the native APK.

The first expansion candidates are:
- ARM64 Android phones;
- 32-bit ARM Android phones, only after an `armeabi-v7a` build and runtime tests;
- x86_64 Android emulator/test devices;
- other Android CPU/ABI variants only when the full native app dependency set supports them.

### Generic Android system tier

Android GSI is the broadest standards-based starting point, not a universal image. Android's published GSI requirements include an unlocked bootloader, full Treble compliance and a device launched with Android 9 / API 28 or later; a device upgraded from older Android may or may not qualify. A failed compatibility check must stop before any image write. See the [GSI requirements](https://developer.android.com/topic/generic-system-image).

GKI reduces kernel fragmentation by separating architecture-wide generic kernel code from hardware-specific vendor modules and exposing a stable KMI. It does not remove the need for vendor modules, device trees, HALs or board-specific evidence. See the [GKI project](https://source.android.com/docs/core/architecture/kernel/generic-kernel-image) and [kernel module overview](https://source.android.com/docs/core/architecture/kernel/modules).

### Device-specific port families

Do not group devices by brand alone. The profile key includes vendor, exact marketing model, board codename, SoC and hardware revision. A single SoC family may still require multiple board/display/camera/modem configurations. A port can share a build base only when its manifests, kernel interfaces and vendor artifacts are proven compatible.

The profile registry lives in [`mobile-os/device-profiles/registry.v1.json`](../mobile-os/device-profiles/registry.v1.json). Each profile uses [the device-profile schema](../schemas/dak-phone-profile.v1.schema.json). Empty registry entries mean “not yet qualified”, not “unsupported forever”.

## iPhone and other locked platforms

iPhone devices are included in the product compatibility goal, but their initial tier is the DAK companion/PWA experience. Apple documents a hardware-rooted secure boot chain in which the bootloader, kernel and other startup components are signature-verified by Apple. A normal developer-controlled DAK firmware installation or general-purpose dual boot is therefore not an available universal path. See [Apple's iPhone/iPad boot-process security guide](https://support.apple.com/en-afri/guide/security/secb3000f149/web).

Do not promise a DAK ROM, a boot menu or arbitrary OS replacement on all iPhone models. Any future deeper integration must be evaluated per model and supported by a legal, reproducible, user-recoverable boot path; no speculative exploit or bypass is part of the product plan.

The same principle applies to locked Android devices, carrier-restricted variants, obscure SoCs and unsupported feature phones: use the companion tier where possible, and do not attempt firmware modification without a supported boot/recovery path.

## Hardware profile contract

Every Android device port records:
- manufacturer, marketing name, exact model, board codename and hardware revision;
- SoC vendor/model, CPU architecture, ABI(s), GPU, display and touch controller;
- Android launch/API baseline, Treble/VINTF status, GKI/KMI version, kernel source and configuration provenance;
- bootloader lock/unlock state, AVB chain, partition layout, recovery and rollback evidence;
- vendor image/module/HAL provenance and license status;
- status for display, touch, Wi-Fi, Bluetooth, cellular/VoLTE where applicable, GNSS, camera, audio, sensors, USB, suspend/resume, power and thermal behavior;
- exact source revision, build manifest, image hashes, test-suite versions, logs and known limitations.

Unknown values remain unknown. A device profile cannot claim a feature as supported without test evidence. Do not copy unlicensed proprietary blobs into the repository.

## Safety and release rules

1. Device detection is read-only. It must not unlock a bootloader, wipe user data, alter partitions or flash firmware.
2. Installation remains disabled until exact-device identity, unlock eligibility, image variant, backups, recovery path and rollback procedure are verified.
3. Never guess a codename, partition map, slot, firmware package or vendor module.
4. Preserve the original device OS and user data unless a separate, explicit, model-specific install flow is approved.
5. Failed checks must offer a safe companion mode, not a partially compatible flash attempt.
6. P0/P1/P2/P3 status is device-specific and backed by evidence. A generic GSI boot is not equivalent to full hardware support.
7. No “all phones supported” release claim is allowed until every listed profile has its level, limitations and test record published.

## Implementation order

1. Maintain the universal companion tier and record exact Android API/ABI compatibility.
2. Add read-only device identification and a profile registry that can scale to many thousands of model/board combinations.
3. Establish the GSI/VINTF/GKI validation toolchain and safe compatibility check, without flashing.
4. Build device-port adapters around SoC, board and vendor interfaces, not brand-name branches.
5. Promote qualified devices through P1 → P2 → P3 only when their acceptance evidence is complete.
6. Keep iPhone and devices with locked/unavailable boot chains on companion mode unless an official/recoverable path becomes available.

This is the support architecture for the whole phone portfolio. It does not imply that a ROM has already been built for any phone.
