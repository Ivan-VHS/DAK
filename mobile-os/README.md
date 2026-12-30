# DAK ANTHEM — Mobile Operating System

**Product:** DAK ANTHEM  
**Edition:** autonomous smartphone operating system and native platform  
**Architecture baseline:** AOSP-compatible platform, Linux GKI, vendor BSP and Treble HAL  
**Native implementation:** ISO C11/C17 contracts and policy core  
**Status:** architecture, bounded host-verifiable native core and platform porting foundation; no bootable device image is claimed.

DAK ANTHEM is the canonical mobile OS product in the DAK repository. The `mobile-os/` tree owns the native operating-system foundation, platform integration, security, device ports and release engineering. It is not merely a launcher theme, PWA or renamed APK.

## Unified mobile product boundary

The existing `mobile-dak/` tree contains the DAK ANTHEM touch-first shell, user-facing mobile experience and Android companion/application surface. It is integrated as the mobile interaction layer of the same DAK ANTHEM product; it does not replace or claim to be the native kernel/firmware.

**Cross-platform ownership:** `mobile-os/native/` is the canonical portable C11 system core. It is compiled into the native Qt desktop and Android/JNI frontends through `mobile-dak/native/`; it is not a second mobile-only kernel. The x86-64 PC boot/kernel and ARM64 phone platform adapters remain separate hardware profiles of the same DAK product. See [Unified Desktop and Mobile Platform v1](../docs/UNIFIED_DESKTOP_MOBILE_PLATFORM_V1.md).

DAK ANTHEM owns:
- the mobile product architecture, service contracts, native implementation and integration policy;
- device-port definitions and build manifests;
- boot, security, recovery and OTA integration;
- Mora Mobile system shell and mobile system applications;
- feature acceptance tests and device-level release evidence.

The first practical port should use an AOSP-compatible platform with Linux GKI and the target vendor's BSP/HAL. This preserves device-specific modem, GPU, camera, audio, sensor and connectivity implementations while DAK owns the system layer above stable interfaces. Mainline Linux + Wayland remains an alternative porting track when a target has sufficient driver support.

## Implemented host-verifiable foundations

The portable C11 policy library in `native/` provides bounded decisions for the 13 feature contracts (context quiet, outbox undo, power budget, ghost collections, one-hand mode, privacy audit, focus capsule, local vision admission, adaptive color, sandbox capabilities, hibernation, subscription ledger and simplicity mode).

The `dak_anthem_core` C11 library implements additional architecture contracts from the DAK ANTHEM specification:
- validated boot-information and physical-region descriptors;
- fixed-capacity capability spaces with generation handles, rights attenuation and revocation;
- bounded display damage tracking;
- read-only PMIC/power-policy evaluation;
- bounded Russian/canonical `::` pipeline parsing and execution;\n- fixed page pool, bounded hybrid scheduler, atomic SPSC IPC ring and scoped arena.

These are portable policy/contracts, not the privileged platform adapter. AOSP services, HAL providers, persistent storage, SELinux domains and hardware effects require target integration.

## Build and verify

Requires CMake 3.22+ and a C11 compiler:

```sh
cmake -S mobile-os/native -B build/dak-anthem-native \
  -DDAK_MOBILE_POLICY_BUILD_TESTS=ON
cmake --build build/dak-anthem-native --parallel
ctest --test-dir build/dak-anthem-native --output-on-failure
```

Optional GCC/Clang ASan and UBSan:

```sh
cmake -S mobile-os/native -B build/dak-anthem-native-asan \
  -DDAK_MOBILE_POLICY_BUILD_TESTS=ON \
  -DDAK_MOBILE_POLICY_ENABLE_SANITIZERS=ON
cmake --build build/dak-anthem-native-asan --parallel
ctest --test-dir build/dak-anthem-native-asan --output-on-failure
```

## iPhone compatibility and dual-boot track

The separate iPhone target is documented in [mobile-os/ios/README.md](ios/README.md). It includes a read-only SoC compatibility registry and boot-selection contract. iPhone hardware does not share the generic AOSP/GKI port assumptions below; no iPhone DAK image or persistent dual-boot selector is currently qualified.

## Documentation

- [Architecture](docs/ARCHITECTURE.md)
- [Feature contracts](docs/FEATURES.md)
- [Device porting and build](docs/DEVICE_PORTING.md)
- [Security model](docs/SECURITY.md)
- [Delivery roadmap](docs/ROADMAP.md)
- [Native C11 implementation](native/README.md)
- [Machine-readable system contract](contracts/mobile-system.v1.json)

## Device/release gates

No reference phone has yet been selected. This branch does not claim a completed Android platform build, bootloader integration, vendor binaries, modem/camera/GPU support, verified-boot keys, signed OTA, physical-device boot or production release. Those remain explicit, evidence-based porting gates.


## PC installer and device qualification

The desktop installer source is in [installer/](installer/). It provides a Tkinter launcher, Android ADB/fastboot discovery, Ed25519-signed bundle verification, per-image SHA-256 checks, and a release-gated A/B staging path. It builds as a Windows desktop executable with installer/build-windows.ps1; Python source can also run on Linux and macOS.

The checked-in device matrix and trusted release-key store are intentionally empty. Consequently the installer can inspect connected phones and verify only packages signed by a key explicitly provisioned by a release owner, but it cannot flash any currently known phone. A device profile must be exact-model, codename, SoC, firmware, partition, boot-menu and rollback qualified before the installer accepts a write.

The installer never unlocks a bootloader, wipes userdata, erases arbitrary partitions, selects the new active slot or reboots after staging. It is not a universal phone flasher, and it does not support iPhone firmware installation. See [installer/README.md](installer/README.md) for bundle format and build instructions.
