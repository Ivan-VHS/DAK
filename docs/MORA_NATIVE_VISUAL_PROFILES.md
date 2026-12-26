# Mora native visual profiles

The Qt 6 Widgets target `dak_mora_native` now exposes six switchable native desktop profiles from the top bar. The profile registry is stored in `mora/theme.json` under `visualProfiles`; C++ validates every palette and geometry value before accepting the registry. If the file is unavailable or the six-entry registry is invalid, the native shell falls back to its built-in six-profile set.

| Profile | Intended workspace | Native treatment |
|---|---|---|
| Noir | Everyday default | Matte graphite, white text, signal yellow, restrained depth |
| Light | Reading and office work | Warm white surfaces, dark text, yellow actions, low visual noise |
| Studio | Creative work | Deep media surfaces, softer panels and a low-contrast waveform backdrop |
| Dev | Engineering | Monospaced typography, compact controls and a subtle alignment grid |
| Gaming | Illidia / game library | Larger targets, stronger panel geometry and diagonal signal-yellow accents |
| Retro | Low-resource / classic mode | Square controls, terminal typography and subtle scanlines |

## Runtime behavior

- The top-bar selector is a real `QComboBox` in the native Qt application, not a browser control.
- A selection updates the desktop stylesheet, backdrop painter and already-open Mora application windows.
- The selected profile is persisted in `QSettings` as `shell/visual-profile` and restored on next launch.
- Existing dark/light design tokens remain the shared baseline; profile-specific palettes and geometry are data-driven by the theme JSON.
- The `--self-test` path visits all six profiles and verifies that each selector entry applies successfully.

## Build and verification

The existing CMake target remains the native entry point:

```sh
cmake -S . -B build -DDAK_BUILD_NATIVE_MORA=ON
cmake --build build --target dak_mora_native
QT_QPA_PLATFORM=offscreen ./build/dak_mora_native --self-test
```

CMake only creates this target when a C++ compiler and Qt 6 Widgets (6.4 or newer) are available. The dedicated `.github/workflows/mora-native-qt.yml` job installs Qt 6, builds `dak_mora_native`, and runs `dak-mora-native-smoke` headlessly.

## Explicit boundary

This is the native Mora desktop application running as a host-OS process. Its top-level windows, focus, display scaling and lifetime are still managed by the host window system. Six visual profiles do not by themselves implement the DAK kernel compositor, native session manager, device drivers, or boot-to-desktop path.
