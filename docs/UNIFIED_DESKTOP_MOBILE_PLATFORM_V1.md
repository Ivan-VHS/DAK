# DAK — Unified Desktop and Mobile Platform v1

**Status:** active consolidation baseline  
**Product:** DAK  
**Source of truth:** this document for cross-platform ownership; subsystem documents remain authoritative for implementation details.

## Decision

DAK is one operating-system product with shared system contracts, native core libraries, application catalogue, identity/session model and Mora experience. PC and phone are different hardware profiles of that product. They must not be presented as one identical kernel binary: PC is currently x86-64, while the first practical phone profile is ARM64 on an AOSP-compatible platform with Linux GKI and the device vendor's BSP/HAL.

The shared C11 core is compiled into both the desktop-native and Android-native frontends. Architecture-specific boot, kernel, device and UI adapters remain separate behind versioned contracts. A common source tree and ABI do not make hardware drivers interchangeable.

## Canonical source ownership

| Concern | Canonical owner | Rule |
|---|---|---|
| PC firmware and boot image | `boot/`, `kernel/boot/` | Active x86-64 Limine/DAKBoot path. Do not treat prototypes elsewhere as the active boot path. |
| PC kernel mechanisms | `kernel/` and its architecture adapters | Native kernel authority; the currently verified image is still a pre-user-session stage. |
| Shared OS policy and runtime core | `mobile-os/native/` | Canonical portable C11 capability, memory/runtime, scheduler, IPC and policy contracts. Both frontends consume this source. |
| Shared local IPC framing | `mobile-os/native/src/anthem_bus.c` | Canonical AnthemBus v1 framing and grant contract. Platform transport functions are compiled only where supported. |
| Desktop shell | `desktop-native/` | Native Qt Mora host shell; it is not yet launched by the DAK kernel. |
| Phone shell | `mobile-dak/android/` | Native Android/Compose shell and JNI adapter. The debug app is not a firmware image or ROM. |
| Browser compatibility surface | `desktop/`, `mobile-dak/` | Preview/installable web surfaces; browser execution is not kernel execution. |
| Domain/application adapters | `mobile-dak/native/` and owning project repositories | Project-specific app logic only. This is not a second kernel or a second OS core. |
| Mobile platform integration | `mobile-os/` | ARM64/AOSP-GKI device integration, service adapters, security, recovery and release gates. |
| Legacy mobile build entry | `mobile-dak/os/` | Compatibility CMake entry only. The old duplicate implementation is superseded by `mobile-os/native/`. |

## Hardware profiles

### PC profile

- Target: x86-64.
- Boot: the active `boot/build-iso.sh` and QEMU BIOS/UEFI test path.
- User interface: desktop-native Qt Mora, plus browser preview.
- Current maturity: boot and kernel bootstrap evidence exists, but the active kernel path does not yet start a native user process, service supervisor or Mora session.

### Phone profile

- Target: ARM64.
- First integration baseline: AOSP-compatible platform, Linux GKI and the selected device's vendor BSP/Treble HAL.
- Shell: DAK ANTHEM Android/Compose, sharing the portable C11 core through JNI; PWA remains a browser fallback.
- Current maturity: native app and policy/core contracts exist. No reference phone, DAK ROM, signed boot image, device tree, vendor bridge, modem/camera/GPU port, recovery or OTA image is qualified.

The phone profile is not allowed to claim that the PC x86-64 kernel boots on ARM64. A direct DAK ARM64 kernel is a later, separately qualified architecture decision; the first phone port uses the supported platform kernel and integrates DAK services above stable platform interfaces.

The phone goal is a multi-vendor portfolio, not a one-device exception. Use the [Universal Phone Compatibility v1](UNIFIED_PHONE_COMPATIBILITY_V1.md) support tiers and the versioned [device profile registry](../mobile-os/device-profiles/registry.v1.json) to track exact models. The Android companion now declares four standard ABIs (`armeabi-v7a`, `arm64-v8a`, `x86`, `x86_64`); CI must prove the actual native APK builds for all four. This broadens app packaging, but does not make a device eligible for a firmware port.

## Shared contracts and visual system

1. Keep the portable system core in C11 with fixed-width, versioned structures and explicit ownership/lifetime rules.
2. Use generation-bound capability handles and fail-closed authorization. A policy decision is not a hardware effect; a platform adapter must enforce it.
3. Use AnthemBus v1 for bounded local service messages. It validates the packet envelope; a receiver must still validate the payload schema and authorization before dispatch.
4. Keep the application catalogue canonical and declarative. A catalogue entry never implies that a process is installed, executable or privileged.
5. Mora is the common shell identity and interaction model. Qt, Compose and browser adapters may differ in widgets but must share navigation semantics, capability states, app identity, accessibility behavior and versioned design tokens.
6. Use the canonical DAK black / white / yellow semantic palette from `mora/theme.json`; do not introduce a second mobile or desktop palette.
7. Audio/DSP domain functionality remains owned by VentuSample, not the OS kernel or shared shell.

## Unified build and verification

Run each profile's tests independently; a green host test is not evidence of device boot.

**Portable OS core (Linux host):**

```sh
cmake -S mobile-os/native -B build/dak-system-core \
  -DCMAKE_BUILD_TYPE=Debug \
  -DDAK_MOBILE_POLICY_BUILD_TESTS=ON
cmake --build build/dak-system-core --parallel
ctest --test-dir build/dak-system-core --output-on-failure
```

**Legacy build command (kept as an alias):**

```sh
cmake -S mobile-dak/os -B build/dak-mobile-os \
  -DCMAKE_BUILD_TYPE=Debug \
  -DDAK_ANTHEM_OS_BUILD_TESTS=ON
cmake --build build/dak-mobile-os --parallel
ctest --test-dir build/dak-mobile-os --output-on-failure
```

**PC kernel image and QEMU:**

```sh
boot/build-iso.sh --work-dir build/dak-boot --output build/DAK-Stage1-x86_64.iso
boot/test-qemu.sh --iso build/DAK-Stage1-x86_64.iso
```

Use the OVMF arguments documented in [BOOTABLE_IMAGE.md](BOOTABLE_IMAGE.md) when verifying UEFI.

**Desktop-native shell:**

```sh
cmake -S desktop-native -B build/desktop -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/desktop --parallel
ctest --test-dir build/desktop --output-on-failure
```

**Android shell:**

```sh
gradle -p mobile-dak/android :app:testDebugUnitTest
gradle -p mobile-dak/android :app:assembleDebug
```

The desktop and Android CMake projects both reach `mobile-os/native/` through `mobile-dak/native/`; they therefore compile the same portable system libraries. The shared core is tested directly in its canonical build, while UI/platform adapters retain their own build and smoke tests.

## Release gates

| Gate | Required evidence | Current state |
|---|---|---|
| Shared source ownership | One canonical C11 core; no duplicate mobile IPC implementation | Consolidated in this branch; CI must pass before merge. |
| PC boot | Reproducible x86-64 image and BIOS/UEFI QEMU logs | Stage 1/bootstrap only. |
| PC userland | Ring 3 process, syscall dispatcher, ELF loader, service supervision and kernel-launched Mora | Not complete; see [userland vertical slice](DUCK_USERLAND_VERTICAL_SLICE_V1.md). |
| Phone platform | Exact ARM64 device/codename, reproducible AOSP/GKI build and vendor provenance | Blocked until a reference phone is selected. |
| Phone services | Platform adapters, SELinux-enforced service identities, authenticated IPC and real permission integration | Not complete. |
| Phone recovery/release | Signed boot chain, AVB, encryption, recovery, A/B OTA and physical-device tests | Not complete. |
| Cross-device experience | Shared app/session contracts, migration and conflict tests, offline behavior | Partial contracts only; not a production sync service. |

## Non-negotiable safety rules

- No generic flashing script or guessed partition map.
- No claim of a bootable phone OS before a device-specific image boots and passes recovery tests.
- No claim of a complete PC OS while the active boot path halts before userland.
- No kernel privilege inferred from a PWA, Android APK, Qt host app or passing policy test.
- No silent removal of existing project code: migrate ownership and build references first, then retire duplicates with compatibility notes.

## Immediate next engineering sequence

1. Keep the common C11 core and AnthemBus as the single source and test them in CI.
2. Link that exact core into desktop Qt and Android JNI builds.
3. Add shared Mora tokens/catalogue and common app/session/capability conformance tests.
4. Complete the PC userland vertical slice on the existing x86-64 boot path.
5. Select one supported ARM64 phone and build the unmodified platform first; then integrate DAK services and Mora Mobile.
6. Qualify security, recovery, update and physical-device behavior before publishing an installable phone image.
