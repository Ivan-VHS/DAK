# MORA Desktop Shell v1 — implementation addendum

This addendum documents the native-host shell implemented on `feat/mora-native-desktop-shell-v1` from the supplied black / white / yellow desktop reference.

## Shell surface

The Qt 6 desktop presents a graphite workspace, yellow settings and Start actions, white desktop application tiles, a compact status/date/time bar, and a white bottom dock. Desktop tiles are generated from the actual MORA application catalogue. The Start panel searches those same records and dispatches through the existing `NativeApps` and `ApplicationLauncher` paths; entries without a native handler remain clearly identified as not ported instead of being presented as working apps.

The dock exposes pinned Files, Notes and Calculator launchers, buttons for windows owned by this Qt shell, four shell workspaces, quick settings, a notification panel, a calendar and the system overview. Task buttons activate or minimize tracked DAK-owned Qt dialogs. Workspace switching hides and restores those dialogs only; it does not create host-OS-wide virtual desktops and does not isolate external processes.

Quick settings persist local preferences through `QSettings`: interface scale (75–200%), reduced motion and eco visual mode. Existing native settings, audio routing, GPU/NPU monitor and device panels are opened through the existing catalogue routes. The shell does not silently change host devices.

The notification panel stores bounded local shell events (up to 30 entries). It is not a claim of kernel-originated or system-wide notification delivery.

## Geometry and motion

`foundation/desktop_scene.h` and `.c` provide a versioned, bounded C11 contract for display dimensions, scale, work-area metrics, desktop icon grid geometry, dock item placement, host-window clamping and animation budgets. Inputs outside the declared display, scale, icon or boolean bounds are rejected. Window placement is clamped to the current display work area before geometry is applied.

The motion profile uses short, purposeful transitions: a small anticipatory panel offset, opacity reveal, eased panel placement, eased window arrangement and a brief notification attention pulse. The implementation applies familiar animation principles such as clear staging, anticipation, secondary action and slow-in/slow-out timing without making motion a prerequisite for interaction. Reduced-motion and eco-visual settings switch these transitions off; the C contract returns zero durations in those modes.

## Host / kernel boundary

This implementation remains a native Qt application running on the current host OS. It manages only DAK-owned Qt child dialogs and shell controls. External processes continue to be launched by the existing launcher and remain subject to the host window manager. Reaper policy contracts continue to describe admission and allowed state transitions; they do not by themselves provide compositor, kernel input routing or process isolation.

The DAK kernel-owned compositor, authenticated user-process boundary, display/input driver ownership and kernel desktop session remain separate engineering milestones. No kernel compositor or system-wide window manager is claimed as completed by this host-shell work.

## Build and test

The `desktop-native/CMakeLists.txt` target `dak-desktop-scene` builds the C11 geometry contract and registers `native-desktop-scene-contract`. The Qt shell smoke test also checks for the Start control, desktop canvas, app grid, clock and four workspace controls.

Standalone C verification used:

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror \
  -fsanitize=address,undefined -fno-omit-frame-pointer \
  -Ifoundation foundation/desktop_scene.c \
  desktop-native/tests/test_desktop_scene.c \
  -o test_desktop_scene
./test_desktop_scene
```

Result on the implementation host: `DAK desktop scene contracts: PASS`.

The Qt target and offscreen smoke test still require a Qt 6.4+ Widgets SDK. `Qt6Widgets` was not available on the current execution host, so that build and the platform matrix remain unverified here.
