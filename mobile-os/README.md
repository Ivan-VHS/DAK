# DAK Mobile OS

**Product:** DAK Mobile OS  
**Edition:** standalone smartphone operating system  
**Architecture baseline:** AOSP-compatible platform, Linux GKI, vendor BSP and Treble HAL  
**Native policy core:** C11  
**Status:** independent architecture and host-testable policy core started; no device ROM or bootable image is claimed.

DAK Mobile OS is a standalone mobile operating-system product owned by the DAK repository. It is not a launcher theme, PWA, Android companion application or renamed APK.

## Product boundary

The existing `mobile-dak/` tree is **DAK ANTHEM**: a touch-first shell/PWA and Android companion. It remains a separate product surface and must not be represented as the mobile OS firmware.

DAK Mobile OS owns:
- its mobile product architecture, service contracts, native implementation and integration policy;
- device-port definitions and build manifests;
- boot, security, recovery and OTA integration owned by DAK;
- the Mora Mobile system shell and mobile system applications;
- feature acceptance tests and device-level release evidence.

The first practical port should use an AOSP-compatible platform with Linux GKI and the target vendor's BSP/HAL. This preserves the device-specific modem, GPU, camera, audio, sensor and connectivity implementations while DAK owns the system layer above stable interfaces. Mainline Linux + Wayland remains an alternative porting track when a target has sufficient driver support.

## Current implementation

The initial portable C11 policy library is in `native/`. It provides bounded, host-testable decision logic for all 13 product features:
1. context-aware quiet mode;
2. cancellable outbound queue;
3. battery/thermal/network background budgets;
4. virtual file collections;
5. one-hand interaction profile;
6. privacy access counters;
7. focus call filtering;
8. local-vision admission;
9. adaptive display profile hints;
10. fail-closed sandbox capability calculation;
11. app hibernation eligibility;
12. confirmed subscription reminders;
13. low-cognitive-load launcher profile.

This library is a policy core, not the privileged platform adapter. Android/AOSP services, HAL providers, persistent storage, SELinux domains and actual hardware effects still require target integration.

## Build and verify the policy core

Requires CMake 3.22+ and a C11 compiler:

```sh
cmake -S mobile-os/native -B build/dak-mobile-policy \
  -DDAK_MOBILE_POLICY_BUILD_TESTS=ON
cmake --build build/dak-mobile-policy --parallel
ctest --test-dir build/dak-mobile-policy --output-on-failure
```

Optional GCC/Clang AddressSanitizer and UndefinedBehaviorSanitizer:

```sh
cmake -S mobile-os/native -B build/dak-mobile-policy-asan \
  -DDAK_MOBILE_POLICY_BUILD_TESTS=ON \
  -DDAK_MOBILE_POLICY_ENABLE_SANITIZERS=ON
cmake --build build/dak-mobile-policy-asan --parallel
ctest --test-dir build/dak-mobile-policy-asan --output-on-failure
```

## Product documents

- [Architecture](docs/ARCHITECTURE.md)
- [Feature contracts](docs/FEATURES.md)
- [Device porting and build](docs/DEVICE_PORTING.md)
- [Security model](docs/SECURITY.md)
- [Delivery roadmap](docs/ROADMAP.md)
- [Machine-readable system contract](contracts/mobile-system.v1.json)

## Non-claims

No phone model has yet been selected as the reference target in this work. Therefore this change does not claim a completed Android fork, bootloader integration, vendor blobs, modem operation, camera/GPU support, verified boot keys, signed OTA, physical-device boot or production release. Those are explicit porting and release gates.
