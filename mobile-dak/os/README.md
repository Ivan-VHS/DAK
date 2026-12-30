# DAK ANTHEM — mobile core compatibility entry

This directory is retained so existing build commands continue to work. It is **not** a separate mobile operating-system architecture or a second implementation of the system IPC layer.

The canonical portable system core is [`mobile-os/native/`](../../mobile-os/native/), and the selected phone platform strategy is documented in [`mobile-os/docs/ARCHITECTURE.md`](../../mobile-os/docs/ARCHITECTURE.md): ARM64, AOSP-compatible platform, Linux GKI and the device's vendor BSP/Treble HAL.

The old standalone Linux/Wayland phone plan is superseded. Its implemented AnthemBus v1 framing, authorization and Linux socket transport have been moved into the canonical `mobile-os/native/` source and are tested there. This compatibility project delegates to that CMake project; it must not grow duplicate source files, service implementations or platform claims.

## Existing command remains supported

```sh
cmake -S mobile-dak/os -B build/dak-mobile-os \
  -DCMAKE_BUILD_TYPE=Debug \
  -DDAK_ANTHEM_OS_BUILD_TESTS=ON
cmake --build build/dak-mobile-os --parallel
ctest --test-dir build/dak-mobile-os --output-on-failure
```

For the canonical command, use:

```sh
cmake -S mobile-os/native -B build/dak-system-core \
  -DCMAKE_BUILD_TYPE=Debug \
  -DDAK_MOBILE_POLICY_BUILD_TESTS=ON
cmake --build build/dak-system-core --parallel
ctest --test-dir build/dak-system-core --output-on-failure
```

## Important boundaries

- AnthemBus is a tested protocol/transport library, not a running daemon or system service manager.
- The Android app is a native shell and JNI integration surface, not a DAK ROM.
- The mobile platform does not yet have a selected reference phone, boot image, device tree, vendor driver integration, signed release image, recovery or OTA.
- No generic fastboot, partition write or flashing script is provided.

See the [unified desktop/mobile platform](../../docs/UNIFIED_DESKTOP_MOBILE_PLATFORM_V1.md) for the system-wide source map and release gates.
