# MORA native visual core v1

**Status:** shared native appearance ABI implemented and wired into the early kernel boot surface, Qt MORA host desktop and EGL/GLES shell preview. Full kernel-owned graphical sessions remain a later milestone.

## Purpose

MORA must look and behave like one product across native surfaces without forcing Qt, browser runtimes or GPU libraries into the freestanding kernel. The native visual core is therefore a small, immutable C11 profile contract. It carries the palette, spatial scale, interaction dimensions, motion limits and material-depth budget. Rendering remains with the environment that owns the pixels.

## Shared contract

Canonical source:

- `foundation/mora_visual_profile.h`
- `foundation/mora_visual_profile.c`

The profile exposes:

- `dak_mora_visual_profile_2027_dark()` and `dak_mora_visual_profile_2027_light()` — immutable, process-lifetime profiles.
- `dak_mora_visual_profile_default()` — the canonical dark MORA default.
- `dak_mora_visual_profile_validate()` — ABI, token, geometry, motion and material-budget validation.
- `dak_mora_visual_blend()` — deterministic integer RGB interpolation for palette-neutral surface lighting.

Colors use `0xRRGGBB`. There is no heap allocation, Qt dependency, browser runtime, GPU call or hosted C runtime in the profile implementation. It can be compiled into freestanding kernel code or consumed by a native application.

## Visual language

The profile is sourced from `design-system/mora-visual-tokens.v1.json`. Its two semantic palettes remain product-owned; the Future Luminous material treatment does not recolor those tokens.

| Role | Dark MORA | Light MORA |
|---|---|---|
| Canvas | `#090A0D` | `#E8E6DF` |
| Page | `#111317` | `#F6F4EE` |
| Surface | `#191C21` | `#FFFFFF` |
| Elevated | `#242830` | `#F1EFE8` |
| Raised | `#303640` | `#E7E4DB` |
| Primary text | `#F6F2E8` | `#171815` |
| Accent | `#E3B72F` | `#B78B13` |
| Success / warning / danger / info | Product-specific semantic colors | Product-specific semantic colors |

The semantic profile includes an explicit `on_accent` foreground for readable primary controls in both palettes. The geometry contract includes a 44 px minimum interaction target, 58 px top bar, 66 px dock, 260 px sidebar, 316 px widget rail, and panel/window/control radii of 18/22/12 px. Spacing is a shared 4 px-based scale.

Material rendering is intentionally restrained:

1. Recessed fields and controls remain visually distinct from raised panels.
2. Raised surfaces use no more than three elevation levels.
3. A single glass layer is the maximum; blur is not a required runtime feature.
4. Highlights and shadows are achromatic blends of the existing surface color. They never replace accent, warning, error, success, waveform or telemetry colors.
5. Reduced-motion duration is zero. Motion is a consumer choice, not a kernel behavior.

## Integration map

### Kernel boot graphics

`native/kernel/src/kernel.c` validates the default profile before painting the Limine RGB framebuffer. The boot surface uses the same canvas/page gradient and MORA signal accent as the desktop. The profile is linked as a freestanding object by `native/kernel/Makefile`.

This is appearance policy plus a boot-time framebuffer paint. It is not a window manager, desktop session, GPU driver or compositor. The early kernel still reaches its current stop point after initialization.

### Qt MORA desktop

`desktop-native/src/desktop_window.cpp` obtains the shared default profile for its Qt stylesheet. The root desktop, panels, cards, fields, buttons, focus border and semantic status labels now resolve from the same native tokens. Raised cards receive a restrained, neutral contact shadow; the QSS surfaces use a shallow graphite gradient instead of the older independent inline palette.

The native desktop continues to run as a host Qt 6 application. This integration does not move Qt into the kernel.

### Qt Quick UI Foundry

`desktop-native/ui-foundry/src/native_mora_theme.cpp` exposes the same profile through the read-only `NativeMoraTheme` QObject. The QML engine receives that object as a context property; `Theme.qml`, `MaterialSurface`, `DepthCard`, `FoldSurface`, `PrismButton` and `ScenePill` read tokens and material metrics from it. The scene no longer owns a second collection of independent palette values.

The bridge exposes semantic colors, spacing and geometry, minimum target size, motion durations, and neutral highlight/shadow opacity. Dark/light switching updates every bound QML token from the corresponding immutable native profile; the Foundry toolbar exposes this as a live theme control. Its test compares the Qt values with canonical profile tokens. This is still a native host-rendered Qt Quick application, not a kernel UI process.

### Wayland / EGL / GLES shell preview

`native/desktop/shell/main.c` reads the same profile for its canvas, sidebar, top bar, hero surface, cards, side panels and dock. Its native GLES preview draws a simple three-part material treatment: contact shadow, surface face and neutral upper bevel.

The small local forwarding files in `native/desktop/shell/` let the standalone Meson project compile the canonical source without copying the implementation.

### Other native applications

Native applications can include `foundation/mora_visual_profile.h` and link `foundation/mora_visual_profile.c`. The profile describes appearance only. Each application still owns its actual widgets, accessibility tree, input behavior and platform-specific rendering.

## Build and verification

Visual profile contract test:

```sh
make -C native visual-profile-test
```

Full native test entry point:

```sh
make -C native test
```

Kernel compile:

```sh
make -C native/kernel
```

Native Qt desktop and tests:

```sh
cmake -S desktop-native -B build/desktop-native -DBUILD_TESTING=ON
cmake --build build/desktop-native --parallel
ctest --test-dir build/desktop-native --output-on-failure
```

Standalone UI Foundry and native theme bridge:

```sh
cmake -S desktop-native/ui-foundry -B build/ui-foundry -DBUILD_TESTING=ON -DDAK_BUILD_UI_FOUNDRY_STUDIO=ON
cmake --build build/ui-foundry --parallel
ctest --test-dir build/ui-foundry --output-on-failure
```

Standalone GLES shell preview:

```sh
meson setup native/desktop/shell/build native/desktop/shell
meson compile -C native/desktop/shell/build
```

The shared C test checks both profiles, ABI shape, canonical values, spacing order, target-size bounds, motion/material limits, semantic-color collisions and RGB interpolation. A successful contract test is not a substitute for visible-window, accessibility, DPI, GPU or boot-session qualification.

## Explicit maturity boundary

Implemented here:

- one freestanding MORA appearance ABI with immutable dark and light profiles;
- kernel build linkage and validated boot framebuffer appearance;
- Qt desktop stylesheet driven by the shared profile;
- Wayland/EGL/GLES preview driven by the same profile;
- deterministic C conformance tests and build wiring.

Still pending before a complete kernel-owned desktop can be claimed:

- user process loading and isolation, syscall/IPC transport and capability-bound theme resolution;
- kernel-owned session lifecycle, input/seat routing and display-device service;
- DRM/KMS and qualified GPU/driver path for the DAK kernel;
- compositor window lifecycle, decorations, accessibility bridge and real native application session;
- QEMU or hardware boot evidence showing an interactive DAK desktop from kernel entry to application window.

The current live X11 session and Qt desktop are host-backed. The wlroots/EGL components are host-native preview paths. Keep those facts visible in release notes and status dashboards.
