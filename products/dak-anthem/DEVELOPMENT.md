# DAK Anthem development and release lanes

## Development ownership

DAK Anthem work belongs in the mobile source roots listed in [product.v1.json](product.v1.json). Product-specific branches use `work/dak-anthem/<topic>`. Keep mobile kernel/device bring-up, device profiles, power/context services, mobile shell, Android integration and mobile release metadata in this lane.

## Native host contract verification

AnthemBus protocol and Linux socket transport contracts:

```sh
cmake -S src/mobile-dak/os -B build/dak-anthem-bus \
  -DCMAKE_BUILD_TYPE=Debug -DDAK_ANTHEM_OS_BUILD_TESTS=ON
cmake --build build/dak-anthem-bus --parallel
ctest --test-dir build/dak-anthem-bus --output-on-failure
```

Mobile policy, runtime and native OS contract suites:

```sh
cmake -S src/mobile-os/native -B build/dak-anthem-native \
  -DCMAKE_BUILD_TYPE=Debug \
  -DDAK_MOBILE_POLICY_BUILD_TESTS=ON
cmake --build build/dak-anthem-native --parallel
ctest --test-dir build/dak-anthem-native --output-on-failure
```

An optional GCC/Clang sanitizer pass can be enabled with `-DDAK_MOBILE_POLICY_ENABLE_SANITIZERS=ON`.

## Android integration

The Android companion target's toolchain and test expectations are documented in [src/mobile-dak/android/BUILD_AND_TEST.md](../../src/mobile-dak/android/BUILD_AND_TEST.md). Android instrumentation/emulator success must be reported separately from the Linux/ARM64 OS track.

## Release gates

A DAK Anthem OS release is not complete until its exact target device and recovery path are known and verified. Record, at minimum:

1. Product contract/schema and native C11 tests.
2. ARM64 cross-build and reproducible kernel, device-tree and initramfs artifacts for a named device.
3. Verified boot/signing, rollback protection and an auditable key process.
4. Hardware providers for display/touch, storage, networking/radio, sensors, power and battery with honest capability reporting.
5. Signed update, A/B or equivalent recovery/rollback behavior.
6. Physical-device installation, reboot, upgrade, recovery and data-retention tests.
7. Artifact hashes, SBOM/provenance, source revision and release notes.

Use the tag prefix `dak-anthem-v`. Never publish a DAK OS desktop image as a DAK Anthem artifact or combine both products into one release.
