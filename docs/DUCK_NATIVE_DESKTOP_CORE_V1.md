# Duck Native Desktop Core v1

**Status:** executable host-testable C11 subsystem slice.  
**Owner:** Duck OS repository.  
**Build target:** `dak_desktop_core`.  
**Test:** `dak-native-desktop-core`.

## What is implemented in this slice

This change adds a single low-level C11 library used by Mora-facing native code and by future target adapters. It deliberately uses caller-owned buffers, fixed capacities, explicit process ownership and bounded operations.

| Area | Executable behavior |
|---|---|
| 2D renderer | Clipped ARGB fill/blend, bounded line rasterization |
| 3D software fallback | Barycentric triangle rasterization with depth test |
| Font raster boundary | Coverage-bitmap glyph blit into a framebuffer |
| Compositor | Bottom-to-top surface composition, opacity and damage rectangle |
| Window manager | Window lifecycle, owner checks, focus, workspace and geometry |
| Display manager | Mode inventory and callback-based transactional mode change |
| Theme engine | Semantic palette validation and generation-based apply |
| Animation engine | Deterministic Q16.16 easing and bounded timeline |
| Notification center | Bounded retained notifications, lookup and dismissal |
| Accessibility | Semantic node tree, role/label/state and recursive removal |
| Settings | Typed bounded key/value settings store; persistence is delegated |
| App SDK event bus | Per-process event receive filtering and bounded queue |
| System monitor | Validated metric snapshots, CPU/RAM/GPU ratios, network/storage deltas, counter-reset detection and 64-sample history |
| Font engine | Validated caller-owned glyph atlas, strict UTF-8 decoding, codepoint lookup, fallback glyphs, line breaks, tabs and bounded wrapping/clipping |
| Input manager | Device/driver ownership, event-type validation, hot-unplug cleanup and focused-process-only queue reads over the shared HID event queue |
| Touchscreen manager | Bounded contact tracking, surface clipping, tap/swipe/pinch recognition, cancellation and focused-process-only gesture delivery |
| Application launcher | Signed-manifest verifier callback, ABI check, safe entry-path validation, explicit user approval, exact capability set and kernel spawn callback |
| File manager boundary | Canonical absolute-path normalization and traversal rejection |

## Contract and limits

- This is native source code with a host CTest target; it is not yet the kernel-launched Mora session.
- The compositor consumes caller-owned pixel surfaces. The caller supplies them in **bottom-to-top order** and owns their lifetime.
- The application launcher is a user-space admission broker. Signature verification, capability authorization and process creation are injected by trusted providers; a successful manifest registration never executes code by itself. The `registrar_process == 1` convention is a reference boundary and must be bound to the actual system package service by the kernel.
- Input Manager delegates HID parsing to the existing boot-keyboard, mouse and gamepad decoders. Touchscreen events can be routed through the same event contract, but no generic touchscreen controller driver or multi-seat protocol is implemented here. The manager serializes access in the host-testable reference; the embedding service must provide locking in a concurrent session.
- Touchscreen Manager consumes already validated contact samples from the trusted input service, tracks at most ten contacts, clips them to the configured surface and emits bounded tap/swipe/pinch/cancel gestures. It does not parse a touch controller report, perform coordinate calibration, palm rejection or multi-seat routing. The embedding service must serialize mutation.
- The system monitor consumes snapshots from a provider. It calculates metrics and maintains bounded history but does not read CPU MSRs, ACPI sensors, GPU telemetry or physical NIC/storage counters directly. Missing metric families remain absent in the validity mask instead of being reported as zero.
- The triangle rasterizer is a bounded software reference path, not a complete 3D engine, shader compiler, GPU backend or hardware driver.
- The font engine consumes an already rasterized, sorted glyph coverage atlas. It performs strict UTF-8 decoding, glyph lookup, fallback, basic LTR layout and wrapping, but it is not a TTF/OTF parser, Unicode shaping engine or bidirectional layout engine.
- Display mode changes are delegated to a platform callback. This library does not enumerate EDID, program a GPU or modeset physical hardware itself.
- Window ownership is checked against a caller-supplied process ID. Production integration must obtain that identity from the trusted DABI64 syscall boundary; it must not trust an arbitrary UI-provided PID.
- Settings are in-memory only. The filesystem/VFS service must own persistence, permissions, sync and crash recovery.
- File path normalization rejects traversal components; it does not resolve symlinks or replace VFS mount and ACL checks.
- Accessibility nodes represent semantic roles and state. Mora's widget adapters still need to publish accurate names, relations and actions.
- All functions are synchronous and allocation-free. The embedding process must serialize mutation or provide its own locking.

## Build and test

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DDAK_BUILD_NATIVE_MORA=OFF
cmake --build build --target dak_desktop_core_tests dak_application_launcher_tests dak_system_monitor_tests dak_input_manager_tests dak_font_engine_tests dak_touchscreen_manager_tests dak_vfs_mem_tests --parallel
ctest --test-dir build -R 'dak-native-desktop-core|dak-application-launcher|dak-system-monitor|dak-input-manager|dak-font-engine|dak-touchscreen-manager|dak-bounded-vfs' --output-on-failure
```

The desktop tests exercise clipping, alpha composition, depth ordering, owner denial, workspace focus, failed display-mode rollback, theme validation, animation completion, notification capacity, accessibility removal, settings validation, event isolation and path traversal rejection. Application-launcher tests cover signature rejection, ABI admission, unsafe entry paths, explicit approval, exact capabilities and trusted spawn delegation. System-monitor tests cover metric validity, monotonic timestamps, CPU/RAM/GPU ratios, I/O deltas, counter resets and bounded history. Input-manager tests cover trusted device registration, driver ownership, event-type restrictions, focus isolation, hot-unplug and stale-event dropping. Font-engine tests cover UTF-8 scalar validity, glyph atlas validation, fallback lookup, wrapping, tabs and no-partial-draw behavior for malformed text. Touchscreen tests cover tap/swipe/pinch, focused-process isolation, out-of-bounds contacts, timestamp regressions, cancellation and gesture queue limits.

## Remaining integration work

1. Connect the renderer to the GPU runtime through a software/reference backend and a separately qualified hardware backend.
2. Connect the display callback to the active GOP/framebuffer and later to supported vendor display drivers.
3. Bind window/process ownership to the live kernel process table and DABI64 grants.
4. Connect compositor surfaces to the actual Mora C++/Reaper shell and input queue.
5. Connect settings and file operations to a persistent Duck VFS service rather than the in-memory reference store.
6. Add Unicode shaping, font file parsing, clipboard, IME, multi-display lifecycle, accessibility actions and per-seat input semantics.
7. Bind system-monitor providers to read-only kernel/device telemetry, preserve per-source validity and test counter resets under hotplug.
8. Run the root CMake/CTest suite, BIOS/UEFI QEMU boot and target hardware matrix before promoting any module beyond host-tested.

This slice gives real implementations to multiple desktop/graphics responsibilities, but does not mark all 44 Duck subsystems complete.
